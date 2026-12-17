//go:build windows

package main

// Llamadas a Windows (sin cgo): pantallas, ventana del proyector y consola.

import (
	"strings"
	"syscall"
	"time"
	"unsafe"
)

var (
	user32   = syscall.NewLazyDLL("user32.dll")
	kernel32 = syscall.NewLazyDLL("kernel32.dll")

	pEnumDisplayMonitors       = user32.NewProc("EnumDisplayMonitors")
	pGetMonitorInfoW           = user32.NewProc("GetMonitorInfoW")
	pMonitorFromWindow         = user32.NewProc("MonitorFromWindow")
	pEnumWindows               = user32.NewProc("EnumWindows")
	pGetWindowTextW            = user32.NewProc("GetWindowTextW")
	pIsWindowVisible           = user32.NewProc("IsWindowVisible")
	pGetWindowRect             = user32.NewProc("GetWindowRect")
	pSetWindowPos              = user32.NewProc("SetWindowPos")
	pShowWindow                = user32.NewProc("ShowWindow")
	pSetForegroundWindow       = user32.NewProc("SetForegroundWindow")
	pKeybdEvent                = user32.NewProc("keybd_event")
	pSetProcessDpiAwarenessCtx = user32.NewProc("SetProcessDpiAwarenessContext")
	pSetProcessDPIAware        = user32.NewProc("SetProcessDPIAware")
	pSetConsoleOutputCP        = kernel32.NewProc("SetConsoleOutputCP")
	pSetConsoleTitleW          = kernel32.NewProc("SetConsoleTitleW")
)

type rect struct{ left, top, right, bottom int32 }

type monitorInfo struct {
	cbSize  uint32
	monitor rect
	work    rect
	flags   uint32
}

type mon struct {
	r       rect
	primary bool
}

func consoleSetup() {
	pSetConsoleOutputCP.Call(65001) // UTF-8 para los acentos
	t, _ := syscall.UTF16PtrFromString("Lanzador de Challenge Arena (no cerrar)")
	pSetConsoleTitleW.Call(uintptr(unsafe.Pointer(t)))
	// Coordenadas reales de las pantallas aunque Windows use escalado (125 %, 150 %…).
	if pSetProcessDpiAwarenessCtx.Find() == nil {
		pSetProcessDpiAwarenessCtx.Call(^uintptr(3)) // DPI_AWARENESS_CONTEXT_PER_MONITOR_AWARE_V2 (-4)
	} else {
		pSetProcessDPIAware.Call()
	}
}

func monInfo(h uintptr) (monitorInfo, bool) {
	var mi monitorInfo
	mi.cbSize = uint32(unsafe.Sizeof(mi))
	r, _, _ := pGetMonitorInfoW.Call(h, uintptr(unsafe.Pointer(&mi)))
	return mi, r != 0
}

func monitors() []mon {
	var out []mon
	cb := syscall.NewCallback(func(h, hdc, lprc, lparam uintptr) uintptr {
		if mi, ok := monInfo(h); ok {
			out = append(out, mon{r: mi.monitor, primary: mi.flags&1 != 0})
		}
		return 1
	})
	pEnumDisplayMonitors.Call(0, 0, cb, 0)
	return out
}

func findWindow(part string) uintptr {
	var found uintptr
	cb := syscall.NewCallback(func(hwnd, lparam uintptr) uintptr {
		if v, _, _ := pIsWindowVisible.Call(hwnd); v == 0 {
			return 1
		}
		buf := make([]uint16, 256)
		n, _, _ := pGetWindowTextW.Call(hwnd, uintptr(unsafe.Pointer(&buf[0])), 256)
		if n > 0 && strings.Contains(syscall.UTF16ToString(buf[:n]), part) {
			found = hwnd
			return 0
		}
		return 1
	})
	pEnumWindows.Call(cb, 0)
	return found
}

func winRect(h uintptr) rect {
	var r rect
	pGetWindowRect.Call(h, uintptr(unsafe.Pointer(&r)))
	return r
}

func focus(h uintptr) {
	// Truco de la tecla Alt para que Windows permita traer la ventana al frente.
	pKeybdEvent.Call(0x12, 0, 0, 0)
	pKeybdEvent.Call(0x12, 0, 2, 0)
	pShowWindow.Call(h, 9) // SW_RESTORE
	pSetForegroundWindow.Call(h)
	time.Sleep(250 * time.Millisecond)
}

func pressF11() {
	pKeybdEvent.Call(0x7A, 0, 0, 0)
	pKeybdEvent.Call(0x7A, 0, 2, 0)
	time.Sleep(600 * time.Millisecond)
}

// Comprueba que el proyector quedó a pantalla completa en la segunda pantalla
// y, si no, lo mueve allí y lo pone a pantalla completa.
func fixProjector(target rect) {
	var h uintptr
	for i := 0; i < 40 && h == 0; i++ {
		time.Sleep(500 * time.Millisecond)
		h = findWindow("Proyector · Challenge Arena")
	}
	if h == 0 {
		return
	}
	time.Sleep(800 * time.Millisecond)
	cur := func() rect {
		hm, _, _ := pMonitorFromWindow.Call(h, 2) // MONITOR_DEFAULTTONEAREST
		mi, _ := monInfo(hm)
		return mi.monitor
	}
	full := func() bool { return winRect(h) == cur() }

	if cur() != target {
		focus(h)
		if full() {
			pressF11() // salir de pantalla completa en la pantalla equivocada
		}
		pSetWindowPos.Call(h, 0, uintptr(target.left+40), uintptr(target.top+40), 1280, 720, 0x0004|0x0040)
		time.Sleep(400 * time.Millisecond)
	}
	if !full() {
		focus(h)
		pressF11()
	}
	// Devuelve el foco a la ventana de control (título exacto «Challenge Arena»).
	if c := findWindowExact("Challenge Arena"); c != 0 && c != h {
		focus(c)
	}
}

func findWindowExact(title string) uintptr {
	var found uintptr
	cb := syscall.NewCallback(func(hwnd, lparam uintptr) uintptr {
		if v, _, _ := pIsWindowVisible.Call(hwnd); v != 0 && winTitle(hwnd) == title {
			found = hwnd
			return 0
		}
		return 1
	})
	pEnumWindows.Call(cb, 0)
	return found
}

func winTitle(h uintptr) string {
	buf := make([]uint16, 256)
	n, _, _ := pGetWindowTextW.Call(h, uintptr(unsafe.Pointer(&buf[0])), 256)
	return syscall.UTF16ToString(buf[:n])
}
