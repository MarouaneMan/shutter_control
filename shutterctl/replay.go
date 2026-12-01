package main

import (
	"context"
	"fmt"
)

// parseReplay handles "shutterctl replay ROOM BUTTON".
func parseReplay(args []string) (action, error) {
	if len(args) != 2 {
		return nil, usageError("replay needs ROOM and BUTTON, for example: replay office up")
	}
	room, button := args[0], args[1]
	if err := checkNames(room, button); err != nil {
		return nil, err
	}
	return func(ctx context.Context, board *esp32) error {
		return replay(ctx, board, room, button)
	}, nil
}

// replay transmits a waveform built into the firmware once.
// DONE only means the radio sent it, not that the shutter moved.
func replay(ctx context.Context, board *esp32, room, button string) error {
	name := room + " " + button
	reply, err := board.ask(ctx, cmdPlay+name+"\n", "DONE "+name)
	if err != nil {
		return err
	}
	fmt.Println(reply)
	return nil
}
