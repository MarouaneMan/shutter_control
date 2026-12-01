// Command shutterctl records and replays shutter remote signals through the
// ESP32 shutter firmware over USB.
package main

import (
	"context"
	"errors"
	"flag"
	"fmt"
	"os"
	"os/signal"
	"syscall"
)

const usageText = `usage: shutterctl [--port DEVICE] COMMAND [ARGS]

commands:
  status                        check that the firmware is ready
  capture [--seconds N] FILE    record the remote to a CSV file (default 4 seconds)
  waveform ROOM BUTTON          turn recordings/ROOM/BUTTON.csv into a firmware waveform
  list                          show the waveforms in the flashed firmware
  replay ROOM BUTTON            send a waveform once, for example: replay office up
  wifi NAME                     connect the ESP32 to your Wi-Fi (asks for the password)

--port defaults to /dev/ttyUSB0. waveform works without the ESP32.
`

// An action is what a command does once its arguments are checked.
// board is nil for commands that work offline.
type action func(ctx context.Context, board *esp32) error

type command struct {
	parse    func(args []string) (action, error)
	needsUSB bool
}

var commands = map[string]command{
	"status":   {parseStatus, true},
	"capture":  {parseCapture, true},
	"waveform": {parseWaveform, false},
	"list":     {parseList, true},
	"replay":   {parseReplay, true},
	"wifi":     {parseWifi, true},
}

// usageError is a mistake on the command line, answered with the usage text.
type usageError string

func (e usageError) Error() string { return string(e) }

func main() {
	device := flag.String("port", "/dev/ttyUSB0", "")
	flag.Usage = func() { fmt.Fprint(os.Stderr, usageText) }
	flag.Parse()

	// Ctrl-C cancels ctx, so a capture can tell the ESP32 to stop recording.
	ctx, stop := signal.NotifyContext(context.Background(), os.Interrupt, syscall.SIGTERM)
	defer stop()

	err := run(ctx, *device, flag.Args())
	var usage usageError
	switch {
	case errors.As(err, &usage):
		fmt.Fprintln(os.Stderr, err)
		flag.Usage()
		os.Exit(2)
	case err != nil:
		fmt.Fprintln(os.Stderr, err)
		os.Exit(1)
	}
}

func run(ctx context.Context, device string, args []string) error {
	if len(args) == 0 {
		return usageError("missing command")
	}
	cmd, ok := commands[args[0]]
	if !ok {
		return usageError(fmt.Sprintf("unknown command %q", args[0]))
	}
	// Arguments are checked before anything touches the USB port.
	act, err := cmd.parse(args[1:])
	if err != nil {
		return err
	}
	if !cmd.needsUSB {
		return act(ctx, nil)
	}

	board, err := connect(device)
	if err != nil {
		return err
	}
	defer board.close()
	return act(ctx, board)
}
