package main

import (
	"encoding/binary"
	"strings"
	"testing"
)

func words(values ...uint32) []byte {
	out := make([]byte, 0, len(values)*wordSize)
	for _, v := range values {
		out = binary.LittleEndian.AppendUint32(out, v)
	}
	return out
}

func sample(us uint32, level uint32) uint32 { return us<<timeShift | level }

func TestRecordingDecodesSplitStream(t *testing.T) {
	stream := words(sample(5841, 0), sample(5895, 1), endMarker, 0)
	rec := newRecording()
	for i := range stream { // one byte at a time, like a slow USB read
		done, err := rec.add(stream[i:i+1], 1_000_000)
		if err != nil {
			t.Fatal(err)
		}
		if done != (i == len(stream)-1) {
			t.Fatalf("byte %d: done = %v", i, done)
		}
	}
	want := "time_us,level_after_edge\r\n5841,0\r\n5895,1\r\n"
	if got := rec.csv.String(); got != want {
		t.Fatalf("csv = %q, want %q", got, want)
	}
	if rec.edges != 2 {
		t.Fatalf("edges = %d", rec.edges)
	}
}

func TestRecordingRejectsBadStreams(t *testing.T) {
	good := words(sample(100, 0), sample(200, 1), sample(300, 0))
	tests := map[string]struct {
		data []byte
		want string
	}{
		"invalid bit":    {words(sample(100, 0), 100<<timeShift|invalidBit), "corrupted"},
		"time backwards": {words(sample(200, 0), sample(100, 1)), "corrupted"},
		"time in future": {words(sample(721463854, 0)), "corrupted"},
		"lost byte":      {append(good[:5], good[6:]...), "corrupted"},
		"dropped":        {words(sample(100, 0), endMarker, 7), "dropped 7"},
	}
	for name, test := range tests {
		_, err := newRecording().add(test.data, 1_000_000)
		if err == nil || !strings.Contains(err.Error(), test.want) {
			t.Errorf("%s: err = %v, want %q", name, err, test.want)
		}
	}
}

func TestRoomNames(t *testing.T) {
	for _, room := range []string{"office", "living-room-primary", "room2"} {
		if checkNames(room, "up") != nil {
			t.Errorf("%q should be a valid room", room)
		}
	}
	for _, room := range []string{"Office", "living_room", "-office", "office-", "living--room", "living room"} {
		if checkNames(room, "up") == nil {
			t.Errorf("%q should be rejected", room)
		}
	}
	if checkNames("office", "my-button") == nil {
		t.Error("buttons must not contain hyphens")
	}
	if got := symbolName("living-room-primary", "up"); got != "living_room_primary_up" {
		t.Errorf("symbolName = %q", got)
	}
	match := waveformFile.FindStringSubmatch("living-room-primary_up.h")
	if match == nil || match[1] != "living-room-primary" || match[2] != "up" {
		t.Errorf("waveformFile match = %q", match)
	}
}
