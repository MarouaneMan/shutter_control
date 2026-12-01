package main

import "testing"

// The office captures are real recordings; their waveforms are known to work.
func TestFindPressInOfficeCaptures(t *testing.T) {
	tests := []struct {
		file    string
		code    byte
		frames  int
		symbols int
		start   int64
	}{
		{"up.csv", 0x01, 8, 584, 4658905},
		{"down.csv", 0x04, 9, 657, 3674741}, // the capture also holds a STOP press later on
		{"stop.csv", 0x02, 7, 511, 1876874}, // one damaged frame is skipped
	}
	for _, test := range tests {
		symbols, err := readSymbols("../recordings/office/" + test.file)
		if err != nil {
			t.Fatal(err)
		}
		p, err := findPress(symbols)
		if err != nil {
			t.Fatalf("%s: %v", test.file, err)
		}
		if p.buttonCode() != test.code || p.frames != test.frames || len(p.symbols) != test.symbols || p.symbols[0].start != test.start {
			t.Errorf("%s: code %02X, %d frames, %d symbols from %d us", test.file, p.buttonCode(), p.frames, len(p.symbols), p.symbols[0].start)
		}
		if p.remote() != "04 95 FE 01" {
			t.Errorf("%s: remote %s", test.file, p.remote())
		}
		if last := p.symbols[len(p.symbols)-1]; last.low != 1 {
			t.Errorf("%s: last low %d, want 1", test.file, last.low)
		}
	}
}

func TestFindPressRejectsNoise(t *testing.T) {
	symbols, err := readSymbols("../recordings/office/up.csv")
	if err != nil {
		t.Fatal(err)
	}
	if _, err := findPress(symbols[:100]); err == nil {
		t.Fatal("found a press in a fragment with one frame")
	}
}

// A DUO remote: 64-bit frames, and some frames of each press arrive damaged.
func TestFindPressDuo(t *testing.T) {
	symbols, err := readSymbols("testdata/duo-up.csv")
	if err != nil {
		t.Fatal(err)
	}
	p, err := findPress(symbols)
	if err != nil {
		t.Fatal(err)
	}
	if p.bits != 64 || p.remote() != "02 DB 47 01" || p.buttonCode() != 0x01 || p.frames != 4 {
		t.Errorf("%d bits, remote %s, code %02X, %d frames", p.bits, p.remote(), p.buttonCode(), p.frames)
	}
	if len(p.symbols) != 4*65 {
		t.Errorf("%d symbols, want %d", len(p.symbols), 4*65)
	}
}
