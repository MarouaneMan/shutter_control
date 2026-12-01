package main

import (
	"bufio"
	"context"
	"errors"
	"fmt"
	"os"
	"strings"
	"time"

	"golang.org/x/term"
)

// The ESP32 tries a network for 20 seconds before giving up.
const joinTimeout = 30 * time.Second

// parseWifi handles "shutterctl wifi NAME". The password is asked for, so it
// never appears in the shell history.
func parseWifi(args []string) (action, error) {
	if len(args) != 1 {
		return nil, usageError(`wifi needs the network name, for example: wifi "MyHomeWifi"`)
	}
	name := args[0]
	if err := checkWifiText("network name", name, 1, 32); err != nil {
		return nil, err
	}
	password, err := readPassword()
	if err != nil {
		return nil, err
	}
	if err := checkWifiText("password", password, 8, 63); err != nil {
		return nil, err
	}
	return func(ctx context.Context, board *esp32) error {
		return joinWifi(ctx, board, name, password)
	}, nil
}

// joinWifi sends the network to the ESP32, which saves it only if it can connect.
func joinWifi(ctx context.Context, board *esp32, name, password string) error {
	fmt.Printf("Joining %s...\n", name)
	reply, err := board.askWithin(ctx, cmdWifi+name+"\t"+password+"\n", "WIFI ", joinTimeout)
	if err != nil {
		return err
	}
	fmt.Println(strings.TrimPrefix(reply, "WIFI "))
	return nil
}

// readPassword prompts without echo on a terminal, or reads one line from a pipe.
func readPassword() (string, error) {
	if term.IsTerminal(int(os.Stdin.Fd())) {
		fmt.Fprint(os.Stderr, "Password: ")
		password, err := term.ReadPassword(int(os.Stdin.Fd()))
		fmt.Fprintln(os.Stderr)
		return string(password), err
	}
	line, err := bufio.NewReader(os.Stdin).ReadString('\n')
	if err != nil && line == "" {
		return "", errors.New("no password given")
	}
	return strings.TrimRight(line, "\r\n"), nil
}

func checkWifiText(what, text string, minLength, maxLength int) error {
	if len(text) < minLength || len(text) > maxLength {
		return fmt.Errorf("the %s must be %d to %d characters", what, minLength, maxLength)
	}
	if strings.ContainsAny(text, "\t\r\n") {
		return fmt.Errorf("the %s can't contain tabs or line breaks", what)
	}
	return nil
}
