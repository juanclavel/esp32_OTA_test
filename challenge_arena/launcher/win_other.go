//go:build !windows

package main

// Versión mínima para probar el lanzador fuera de Windows.

type rect struct{ left, top, right, bottom int32 }
type mon struct {
	r       rect
	primary bool
}

func consoleSetup()       {}
func monitors() []mon     { return nil }
func fixProjector(t rect) {}
