package main

import (
	"context"
	"fmt"
)

// parseStatus handles "shutterctl status".
func parseStatus(args []string) (action, error) {
	if len(args) != 0 {
		return nil, usageError("status takes no arguments")
	}
	return status, nil
}

func status(ctx context.Context, board *esp32) error {
	reply, err := board.ask(ctx, cmdStatus, "READY ")
	if err != nil {
		return err
	}
	fmt.Println(reply)
	return nil
}
