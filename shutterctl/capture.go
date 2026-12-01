package main

import (
	"bytes"
	"context"
	"encoding/binary"
	"errors"
	"flag"
	"fmt"
	"io"
	"os"
	"strings"
	"time"
)

const (
	maxCaptureSeconds = 600 // the firmware stops by itself 20 s later (kMaxCaptureMs in firmware/capture.h)
	footerTimeout     = 5 * time.Second // time allowed for the ESP32 to finish after "x"
)

// parseCapture handles "shutterctl capture [--seconds N] FILE".
func parseCapture(args []string) (action, error) {
	flags := flag.NewFlagSet("capture", flag.ContinueOnError)
	flags.SetOutput(io.Discard)
	seconds := flags.Float64("seconds", 4, "")
	if err := flags.Parse(args); err != nil {
		return nil, usageError("capture: " + err.Error())
	}
	if flags.NArg() > 1 && strings.HasPrefix(flags.Arg(1), "-") {
		return nil, usageError("capture: put --seconds before FILE")
	}
	if flags.NArg() != 1 {
		return nil, usageError("capture needs exactly one FILE")
	}
	if !(*seconds > 0 && *seconds <= maxCaptureSeconds) {
		return nil, usageError(fmt.Sprintf("--seconds must be above 0 and at most %d", maxCaptureSeconds))
	}
	path := flags.Arg(0)
	duration := time.Duration(*seconds * float64(time.Second))
	return func(ctx context.Context, board *esp32) error {
		return capture(ctx, board, duration, path)
	}, nil
}

// capture records for duration and writes the CSV only if the whole recording is valid,
// so a failed capture never replaces a good file.
func capture(ctx context.Context, board *esp32, duration time.Duration, path string) error {
	rec, err := record(ctx, board, duration)
	if err != nil {
		return err
	}
	if err := os.WriteFile(path, rec.csv.Bytes(), 0o644); err != nil {
		return err
	}
	fmt.Printf("Captured %d transitions, dropped 0. %s\n", rec.edges, path)
	return nil
}

func record(ctx context.Context, board *esp32, duration time.Duration) (*recording, error) {
	started := time.Now()
	stopped := false
	defer func() {
		if !stopped {
			board.send(cmdStopCapture) // best effort, the original error matters more
		}
	}()

	if _, err := board.ask(ctx, cmdStartCapture, "BEGIN"); err != nil {
		return nil, err
	}
	fmt.Println("Recording now.")

	rec := newRecording()
	stopAt := time.Now().Add(duration)
	buf := make([]byte, 16384)
	for {
		if ctx.Err() != nil {
			return nil, errors.New("interrupted, nothing saved")
		}
		if !stopped && time.Now().After(stopAt) {
			if err := board.send(cmdStopCapture); err != nil {
				return nil, err
			}
			stopped = true
		}
		if time.Now().After(stopAt.Add(footerTimeout)) {
			return nil, errors.New("capture ended without a complete footer, nothing saved")
		}

		n, err := board.read(buf)
		if err != nil {
			return nil, err
		}
		// No sample can be newer than the time since we asked to start, plus slack.
		latest := (time.Since(started) + time.Second).Microseconds()
		done, err := rec.add(buf[:n], latest)
		if err != nil {
			return nil, err
		}
		if done {
			if !stopped {
				return nil, errors.New("recording ended early, nothing saved")
			}
			return rec, nil
		}
	}
}

// The ESP32 streams little-endian 32-bit words (see firmware/edge_stream.h):
//
//	bits 31-2  microseconds since recording started
//	bit 1      always 0 for a sample
//	bit 0      signal level after the edge
//
// The stream ends with endMarker followed by a word counting dropped samples.
const (
	endMarker  = 0xffffffff
	wordSize   = 4
	footerSize = 2 * wordSize
	invalidBit = 1 << 1
	levelBit   = 1 << 0
	timeShift  = 2
)

var errCorrupt = errors.New("corrupted USB data, nothing saved. Try again")

// recording turns the sample stream into CSV as it arrives.
type recording struct {
	csv     bytes.Buffer
	pending []byte // bytes of an incomplete word or footer
	last    int64  // time of the previous sample, in microseconds
	edges   int
}

func newRecording() *recording {
	rec := &recording{}
	rec.csv.WriteString("time_us,level_after_edge\r\n")
	return rec
}

// add consumes new bytes and reports whether the footer has arrived.
// latest is the newest sample time that could be genuine.
func (r *recording) add(data []byte, latest int64) (done bool, err error) {
	r.pending = append(r.pending, data...)
	for len(r.pending) >= wordSize {
		word := binary.LittleEndian.Uint32(r.pending)
		if word == endMarker {
			if len(r.pending) < footerSize {
				return false, nil
			}
			if dropped := binary.LittleEndian.Uint32(r.pending[wordSize:]); dropped != 0 {
				return false, fmt.Errorf("the ESP32 dropped %d samples, nothing saved", dropped)
			}
			return true, nil
		}

		// A lost USB byte shifts every later word, which shows up as a set
		// invalid bit or a time that runs backwards or into the future.
		at := int64(word >> timeShift)
		if word&invalidBit != 0 || at < r.last || at > latest {
			return false, errCorrupt
		}
		r.last = at
		fmt.Fprintf(&r.csv, "%d,%d\r\n", at, word&levelBit)
		r.edges++
		r.pending = r.pending[wordSize:]
	}
	return false, nil
}
