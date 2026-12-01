package main

import (
	"context"
	"fmt"
)

// parseList handles "shutterctl list".
func parseList(args []string) (action, error) {
	if len(args) != 0 {
		return nil, usageError("list takes no arguments")
	}
	return list, nil
}

// list prints the waveforms in the flashed firmware, one "ROOM BUTTON" per line.
func list(ctx context.Context, board *esp32) error {
	names, err := board.collect(ctx, cmdList, "WAVEFORM ", "END")
	if err != nil {
		return err
	}
	if len(names) == 0 {
		fmt.Println("The firmware has no waveforms.")
	}
	for _, name := range names {
		fmt.Println(name)
	}
	return nil
}
