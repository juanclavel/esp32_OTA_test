// ChallengeArena.exe: inicia el control del juego en Windows.
//
//  1. Sirve la aplicación (incluida dentro del .exe) en http://127.0.0.1:8765/.
//     Como la dirección es siempre la misma, el navegador conserva preguntas,
//     objetos, fotos y marcador aunque la placa cambie de IP.
//  2. Busca la placa en la red (arena.local y luego toda la red local) y le
//     pasa su IP a la página por /placa. Si la placa se pierde, la vuelve a buscar.
//  3. Abre Chrome o Edge en modo aplicación: el control en la pantalla principal
//     y el proyector a pantalla completa en la segunda pantalla.
//
// Hay que dejar abierta la ventana negra mientras se juega.
package main

import (
	"context"
	_ "embed"
	"flag"
	"fmt"
	"io"
	"net"
	"net/http"
	"os"
	"os/exec"
	"path/filepath"
	"strings"
	"sync"
	"time"
)

//go:embed challenge_arena.html
var pageHTML []byte

const (
	listenAddr = "127.0.0.1:8765"
	baseURL    = "http://" + listenAddr + "/"
	hostname   = "arena.local"
	marker     = "Challenge Arena"
)

var (
	mu      sync.Mutex
	boardIP string
)

func setBoard(ip string) { mu.Lock(); boardIP = ip; mu.Unlock() }
func getBoard() string   { mu.Lock(); defer mu.Unlock(); return boardIP }

func main() {
	ipFlag := flag.String("ip", "", "IP fija de la placa (si no, se busca sola)")
	noProj := flag.Bool("sinproyector", false, "no abrir la ventana del proyector")
	flag.Parse()

	consoleSetup()
	fmt.Println("==============================================")
	fmt.Println("   CHALLENGE ARENA · control del juego")
	fmt.Println("==============================================")
	fmt.Println()

	ln, err := net.Listen("tcp", listenAddr)
	if err != nil {
		// Probablemente el lanzador ya está abierto: solo abrimos otra ventana de control.
		if resp, e := http.Get(baseURL + "placa"); e == nil {
			resp.Body.Close()
			fmt.Println("El control ya estaba abierto; abriendo otra ventana…")
			if br := findBrowser(); br != "" {
				openApp(br, baseURL+"?lanzador", "", false)
			}
			time.Sleep(2 * time.Second)
			return
		}
		fail("No se pudo usar el puerto 8765: %v", err)
	}

	mux := http.NewServeMux()
	mux.HandleFunc("/", func(w http.ResponseWriter, r *http.Request) {
		if r.URL.Path != "/" && r.URL.Path != "/index.html" {
			http.NotFound(w, r)
			return
		}
		w.Header().Set("Content-Type", "text/html; charset=utf-8")
		w.Header().Set("Cache-Control", "no-store")
		w.Write(pageHTML)
	})
	mux.HandleFunc("/placa", func(w http.ResponseWriter, r *http.Request) {
		w.Header().Set("Cache-Control", "no-store")
		io.WriteString(w, getBoard())
	})
	go http.Serve(ln, mux)

	if *ipFlag != "" {
		setBoard(*ipFlag)
		fmt.Printf("Placa (IP fija): %s\n", *ipFlag)
	} else {
		go boardWatcher()
	}

	br := findBrowser()
	if br == "" {
		fmt.Println("No encontré Chrome ni Edge. Abre esta dirección en tu navegador:")
		fmt.Println("   " + baseURL + "?lanzador")
		openDefault(baseURL + "?lanzador")
	} else {
		mons := monitors()
		var proj *rect
		if len(mons) > 1 && !*noProj {
			for i := range mons {
				if !mons[i].primary {
					proj = &mons[i].r
					break
				}
			}
		}
		if proj != nil {
			fmt.Printf("Pantallas: %d · el proyector se abre en la segunda pantalla.\n", len(mons))
			openApp(br, baseURL+"?vista=proyector", fmt.Sprintf("%d,%d", proj.left, proj.top), true)
			time.Sleep(1500 * time.Millisecond)
			openApp(br, baseURL+"?lanzador", "", false)
			go fixProjector(*proj)
		} else {
			fmt.Println("Una sola pantalla: abre el proyector con el botón «Proyector» de la aplicación")
			fmt.Println("(o pon Windows en «Extender» con Win+P y vuelve a abrir este programa).")
			openApp(br, baseURL+"?lanzador", "", false)
		}
	}

	fmt.Println()
	fmt.Println("Control: " + baseURL)
	fmt.Println("NO cierres esta ventana mientras juegas. Para salir, ciérrala.")
	fmt.Println()
	select {}
}

// ---------- Búsqueda de la placa ----------

func boardWatcher() {
	searching := true
	for {
		ip := getBoard()
		if ip != "" {
			if alive(ip) {
				time.Sleep(10 * time.Second)
				continue
			}
			fmt.Printf("[%s] Se perdió la placa (%s). Buscando de nuevo…\n", now(), ip)
			setBoard("")
			searching = true
		}
		if searching {
			fmt.Printf("[%s] Buscando la placa en la red…\n", now())
			searching = false
		}
		if ip := findBoard(); ip != "" {
			setBoard(ip)
			fmt.Printf("[%s] ✔ Placa encontrada: http://%s/\n", now(), ip)
			continue
		}
		time.Sleep(3 * time.Second)
	}
}

func now() string { return time.Now().Format("15:04:05") }

func alive(ip string) bool {
	c, err := net.DialTimeout("tcp", ip+":80", 2*time.Second)
	if err != nil {
		return false
	}
	c.Close()
	return true
}

func isBoard(ip string) bool {
	cl := http.Client{Timeout: 3 * time.Second}
	resp, err := cl.Get("http://" + ip + "/")
	if err != nil {
		return false
	}
	defer resp.Body.Close()
	b, _ := io.ReadAll(io.LimitReader(resp.Body, 4096))
	return strings.Contains(string(b), marker)
}

func findBoard() string {
	// 1) Por nombre: arena.local (mDNS, Windows 10/11).
	ctx, cancel := context.WithTimeout(context.Background(), 3*time.Second)
	addrs, err := net.DefaultResolver.LookupIPAddr(ctx, hostname)
	cancel()
	if err == nil {
		for _, a := range addrs {
			if v4 := a.IP.To4(); v4 != nil && isBoard(v4.String()) {
				return v4.String()
			}
		}
	}
	// 2) Recorriendo la red local (cada /24 de las tarjetas de red activas).
	var cands []string
	seen := map[string]bool{}
	ifs, _ := net.Interfaces()
	for _, ifc := range ifs {
		if ifc.Flags&net.FlagUp == 0 || ifc.Flags&net.FlagLoopback != 0 {
			continue
		}
		as, _ := ifc.Addrs()
		for _, a := range as {
			ipn, ok := a.(*net.IPNet)
			if !ok {
				continue
			}
			v4 := ipn.IP.To4()
			if v4 == nil || !v4.IsPrivate() {
				continue
			}
			for h := 1; h < 255; h++ {
				ip := fmt.Sprintf("%d.%d.%d.%d", v4[0], v4[1], v4[2], h)
				if ip != v4.String() && !seen[ip] {
					seen[ip] = true
					cands = append(cands, ip)
				}
			}
		}
	}
	found := make(chan string, 1)
	sem := make(chan struct{}, 128)
	var wg sync.WaitGroup
	for _, ip := range cands {
		wg.Add(1)
		go func(ip string) {
			defer wg.Done()
			sem <- struct{}{}
			defer func() { <-sem }()
			c, err := net.DialTimeout("tcp", ip+":80", 600*time.Millisecond)
			if err != nil {
				return
			}
			c.Close()
			if isBoard(ip) {
				select {
				case found <- ip:
				default:
				}
			}
		}(ip)
	}
	go func() { wg.Wait(); close(found) }()
	return <-found
}

// ---------- Navegador ----------

func findBrowser() string {
	env := func(k string) string { return os.Getenv(k) }
	paths := []string{
		filepath.Join(env("ProgramFiles"), `Google\Chrome\Application\chrome.exe`),
		filepath.Join(env("ProgramFiles(x86)"), `Google\Chrome\Application\chrome.exe`),
		filepath.Join(env("LOCALAPPDATA"), `Google\Chrome\Application\chrome.exe`),
		filepath.Join(env("ProgramFiles(x86)"), `Microsoft\Edge\Application\msedge.exe`),
		filepath.Join(env("ProgramFiles"), `Microsoft\Edge\Application\msedge.exe`),
	}
	for _, p := range paths {
		if st, err := os.Stat(p); err == nil && !st.IsDir() {
			return p
		}
	}
	return ""
}

func profileDir() string {
	base := os.Getenv("LOCALAPPDATA")
	if base == "" {
		base = os.TempDir()
	}
	d := filepath.Join(base, "ChallengeArena", "navegador")
	os.MkdirAll(d, 0o755)
	return d
}

func openApp(browser, url, pos string, fullscreen bool) {
	args := []string{
		"--app=" + url,
		"--user-data-dir=" + profileDir(), // perfil propio: el control y el proyector comparten datos
		"--no-first-run",
		"--no-default-browser-check",
		"--autoplay-policy=no-user-gesture-required", // sonidos sin tener que hacer clic antes
		"--disable-features=Translate",
	}
	if pos != "" {
		args = append(args, "--window-position="+pos)
	} else {
		args = append(args, "--window-size=1280,800")
	}
	if fullscreen {
		args = append(args, "--start-fullscreen")
	}
	if err := exec.Command(browser, args...).Start(); err != nil {
		fmt.Println("No se pudo abrir el navegador:", err)
	}
}

func openDefault(url string) {
	exec.Command("rundll32", "url.dll,FileProtocolHandler", url).Start()
}

func fail(f string, a ...any) {
	fmt.Printf("\nERROR: "+f+"\n", a...)
	fmt.Println("Pulsa Enter para salir.")
	fmt.Scanln()
	os.Exit(1)
}
