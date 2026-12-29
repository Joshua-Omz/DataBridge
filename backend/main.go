package main

import (
	"databridge-backend/internal/bridge"
	"flag"
	"log"
	"net/http"
	"os"
	"path/filepath"
	"strings"
	"time"
)

func resolveFrontendDir(flagDir string) string {
	if flagDir != "" {
		return flagDir
	}
	if env := os.Getenv("FRONTEND_DIR"); env != "" {
		return env
	}
	candidates := []string{
		filepath.Join("frontend"),
		filepath.Join("..", "frontend"),
	}
	for _, c := range candidates {
		if info, err := os.Stat(c); err == nil && info.IsDir() {
			return c
		}
	}
	return candidates[1]
}

func withCORS(next http.Handler) http.Handler {
	return http.HandlerFunc(func(w http.ResponseWriter, r *http.Request) {
		w.Header().Set("Access-Control-Allow-Origin", "*")
		w.Header().Set("Access-Control-Allow-Methods", "GET, POST, OPTIONS")
		w.Header().Set("Access-Control-Allow-Headers", "Content-Type")
		if r.Method == http.MethodOptions {
			w.WriteHeader(http.StatusNoContent)
			return
		}
		next.ServeHTTP(w, r)
	})
}

func main() {
	defaultAddr := ":8080"
	if port := os.Getenv("PORT"); port != "" {
		defaultAddr = ":" + strings.TrimPrefix(port, ":")
	}

	addr := flag.String("addr", defaultAddr, "HTTP listen address")
	binFlag := flag.String("bin", "", "Path to compiled databridge C binary")
	frontendFlag := flag.String("frontend", "", "Path to static frontend directory")
	flag.Parse()

	binPath := bridge.ResolveBinaryPath(*binFlag)
	frontendDir := resolveFrontendDir(*frontendFlag)

	runner := &bridge.Runner{
		BinPath: binPath,
		Timeout: 15 * time.Second,
	}

	mux := http.NewServeMux()
	mux.HandleFunc("/api/health", func(w http.ResponseWriter, r *http.Request) {
		if r.Method != http.MethodGet {
			http.Error(w, "Method not allowed", http.StatusMethodNotAllowed)
			return
		}
		bridge.WriteJSON(w, http.StatusOK, map[string]string{
			"status":   "ok",
			"binary":   binPath,
			"frontend": frontendDir,
		})
	})
	mux.HandleFunc("/api/run", runner.HandleRun())
	mux.Handle("/", http.FileServer(http.Dir(frontendDir)))

	log.Printf("DataBridge Go API backend listening on http://localhost%s (binary=%s, frontend=%s)\n",
		*addr, binPath, frontendDir)
	if err := http.ListenAndServe(*addr, withCORS(mux)); err != nil {
		log.Fatal(err)
	}
}
