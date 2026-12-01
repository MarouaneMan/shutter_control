package main

import (
	"context"
	"errors"
	"fmt"
	"strings"
	"time"

	"go.bug.st/serial"
)

// Commands understood by firmware/firmware.ino.
const (
	cmdStatus       = "?"
	cmdStartCapture = "c"
	cmdStopCapture  = "x"
	cmdList         = "l"
	cmdPlay         = "p" // followed by "ROOM BUTTON\n"
	cmdWifi         = "w" // followed by "NAME\tPASSWORD\n"
)

const (
	baudRate     = 921_600                // must match kSerialBaud in firmware/firmware.ino
	bootDelay    = 700 * time.Millisecond // the ESP32 may still be printing boot messages
	readTimeout  = 100 * time.Millisecond
	replyTimeout = 4 * time.Second
)

// esp32 is the shutter firmware on the other end of the USB serial link.
type esp32 struct {
	port serial.Port
}

// connect opens the link and leaves the firmware idle with nothing queued.
func connect(device string) (*esp32, error) {
	port, err := serial.Open(device, &serial.Mode{
		BaudRate: baudRate,
		// Keep DTR and RTS released, or the ESP32 resets into its bootloader.
		InitialStatusBits: &serial.ModemOutputBits{},
	})
	if err != nil {
		return nil, fmt.Errorf("%s: %w", device, err)
	}
	board := &esp32{port: port}
	if err := board.settle(); err != nil {
		port.Close()
		return nil, err
	}
	return board, nil
}

func (b *esp32) settle() error {
	if err := b.port.SetReadTimeout(readTimeout); err != nil {
		return err
	}
	time.Sleep(bootDelay)
	// Ends a recording left running by a killed capture. Otherwise the firmware ignores it.
	if err := b.send(cmdStopCapture); err != nil {
		return err
	}
	time.Sleep(readTimeout)
	return b.port.ResetInputBuffer()
}

func (b *esp32) close() error {
	return b.port.Close()
}

func (b *esp32) send(command string) error {
	_, err := b.port.Write([]byte(command))
	return err
}

// read returns whatever arrived within readTimeout, possibly nothing.
func (b *esp32) read(buf []byte) (int, error) {
	return b.port.Read(buf)
}

// ask sends a command and waits for a text line starting with expected.
// An "ERROR ..." line from the firmware becomes the returned error.
func (b *esp32) ask(ctx context.Context, command, expected string) (string, error) {
	return b.askWithin(ctx, command, expected, replyTimeout)
}

// askWithin is ask for commands that take longer than replyTimeout.
func (b *esp32) askWithin(ctx context.Context, command, expected string, timeout time.Duration) (string, error) {
	if err := b.send(command); err != nil {
		return "", err
	}
	deadline := time.Now().Add(timeout)
	for {
		reply, err := b.readLine(ctx, deadline)
		if err != nil || strings.HasPrefix(reply, expected) {
			return reply, err
		}
	}
}

// collect sends a command and gathers every line starting with prefix until the line end.
func (b *esp32) collect(ctx context.Context, command, prefix, end string) ([]string, error) {
	if err := b.send(command); err != nil {
		return nil, err
	}
	var lines []string
	deadline := time.Now().Add(replyTimeout)
	for {
		reply, err := b.readLine(ctx, deadline)
		switch {
		case err != nil:
			return nil, err
		case reply == end:
			return lines, nil
		case strings.HasPrefix(reply, prefix):
			lines = append(lines, strings.TrimPrefix(reply, prefix))
		}
	}
}

// readLine returns the next text line, or the firmware's "ERROR ..." line as an error.
func (b *esp32) readLine(ctx context.Context, deadline time.Time) (string, error) {
	var line []byte
	char := make([]byte, 1) // one byte at a time, so samples after the reply stay queued
	for time.Now().Before(deadline) {
		if ctx.Err() != nil {
			return "", errors.New("interrupted")
		}
		n, err := b.read(char)
		if err != nil {
			return "", err
		}
		if n == 0 {
			continue
		}
		if char[0] != '\n' {
			line = append(line, char[0])
			continue
		}
		reply := strings.TrimSpace(string(line))
		if strings.HasPrefix(reply, "ERROR ") {
			return "", errors.New(reply)
		}
		return reply, nil
	}
	return "", errors.New("no valid reply over USB")
}
