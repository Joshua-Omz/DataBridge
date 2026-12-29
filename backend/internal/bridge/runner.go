package bridge

import (
	"bytes"
	"context"
	"encoding/json"
	"errors"
	"fmt"
	"io"
	"net/http"
	"net/url"
	"os"
	"os/exec"
	"path/filepath"
	"strings"
	"time"
)

const (
	DefaultExchangeURL = "https://httpbin.org/post"
	bodyStartMarker    = "[EXCHANGE_BODY_START]"
	bodyEndMarker      = "[EXCHANGE_BODY_END]"
)

// RunRequest describes an execution request coming from the frontend client.
type RunRequest struct {
	Input       string `json:"input"`
	Mode        string `json:"mode"`
	Target      string `json:"target"`
	ExchangeURL string `json:"exchangeUrl"`
}

// RunResponse mirrors the DataBridge C CLI output and diagnostic streams.
type RunResponse struct {
	OK          bool   `json:"ok"`
	ExitCode    int    `json:"exitCode"`
	DurationMs  int64  `json:"durationMs"`
	Command     string `json:"command"`
	Output      string `json:"output"`
	Stderr      string `json:"stderr"`
	ExchangeLog string `json:"exchangeLog"`
}

// Runner executes the compiled C databridge CLI binary with a hard timeout.
type Runner struct {
	BinPath string
	Timeout time.Duration
}

// WriteJSON encodes payload as JSON with the given HTTP status code.
func WriteJSON(w http.ResponseWriter, status int, payload any) {
	w.Header().Set("Content-Type", "application/json; charset=utf-8")
	w.WriteHeader(status)
	_ = json.NewEncoder(w).Encode(payload)
}

func ResolveBinaryPath(flagPath string) string {
	if flagPath != "" {
		return flagPath
	}
	if env := os.Getenv("DATABRIDGE_BIN"); env != "" {
		return env
	}
	candidates := []string{
		filepath.Join("engine", "build", "databridge"),
		filepath.Join("..", "engine", "build", "databridge"),
		filepath.Join("build", "databridge"),
		filepath.Join("..", "build", "databridge"),
	}
	for _, c := range candidates {
		if info, err := os.Stat(c); err == nil && !info.IsDir() {
			return c
		}
	}
	return candidates[1]
}

func detectTargetFromInput(input, requestedTarget string) string {
	t := strings.ToLower(strings.TrimSpace(requestedTarget))
	if t == "json" || t == "xml" {
		return t
	}
	trimmed := strings.TrimSpace(input)
	if strings.HasPrefix(trimmed, "<") {
		return "json"
	}
	return "xml"
}

func validateExchangeURL(raw string) (string, error) {
	u := strings.TrimSpace(raw)
	if u == "" {
		return DefaultExchangeURL, nil
	}
	parsed, err := url.Parse(u)
	if err != nil || (parsed.Scheme != "http" && parsed.Scheme != "https") || parsed.Host == "" {
		return "", fmt.Errorf("invalid exchangeUrl %q: must be an http:// or https:// URL", raw)
	}
	return u, nil
}

func splitStderrAndExchangeBody(rawStderr string) (string, string) {
	startIdx := strings.Index(rawStderr, bodyStartMarker)
	if startIdx < 0 {
		return strings.TrimSpace(rawStderr), ""
	}
	afterStart := startIdx + len(bodyStartMarker)
	endIdx := strings.Index(rawStderr[afterStart:], bodyEndMarker)
	if endIdx < 0 {
		return strings.TrimSpace(rawStderr), ""
	}
	body := strings.TrimSpace(rawStderr[afterStart : afterStart+endIdx])
	before := strings.TrimSpace(rawStderr[:startIdx])
	after := strings.TrimSpace(rawStderr[afterStart+endIdx+len(bodyEndMarker):])

	var cleanParts []string
	if before != "" {
		cleanParts = append(cleanParts, before)
	}
	if after != "" {
		cleanParts = append(cleanParts, after)
	}
	return strings.Join(cleanParts, "\n"), body
}

func (run *Runner) HandleRun() http.HandlerFunc {
	return func(w http.ResponseWriter, r *http.Request) {
		if r.Method != http.MethodPost {
			http.Error(w, "Method not allowed", http.StatusMethodNotAllowed)
			return
		}

		var req RunRequest
		if err := json.NewDecoder(io.LimitReader(r.Body, 4<<20)).Decode(&req); err != nil {
			WriteJSON(w, http.StatusBadRequest, RunResponse{
				OK:       false,
				ExitCode: 1,
				Stderr:   fmt.Sprintf("Invalid JSON request: %v", err),
			})
			return
		}

		mode := strings.ToLower(strings.TrimSpace(req.Mode))
		if mode == "" {
			mode = "convert"
		}
		if mode != "convert" && mode != "validate" && mode != "exchange" {
			WriteJSON(w, http.StatusBadRequest, RunResponse{
				OK:       false,
				ExitCode: 1,
				Stderr:   fmt.Sprintf("Unsupported mode %q", req.Mode),
			})
			return
		}

		var exchangeURL string
		if mode == "exchange" {
			var err error
			exchangeURL, err = validateExchangeURL(req.ExchangeURL)
			if err != nil {
				WriteJSON(w, http.StatusBadRequest, RunResponse{
					OK:       false,
					ExitCode: 3,
					Stderr:   err.Error(),
				})
				return
			}
		}

		tmpFile, err := os.CreateTemp("", "db-*.txt")
		if err != nil {
			WriteJSON(w, http.StatusInternalServerError, RunResponse{
				OK:       false,
				ExitCode: 1,
				Stderr:   fmt.Sprintf("Failed to create temp input file: %v", err),
			})
			return
		}
		tmpPath := tmpFile.Name()
		defer os.Remove(tmpPath)

		if _, err := tmpFile.WriteString(req.Input); err != nil {
			_ = tmpFile.Close()
			WriteJSON(w, http.StatusInternalServerError, RunResponse{
				OK:       false,
				ExitCode: 1,
				Stderr:   fmt.Sprintf("Failed to write temp input file: %v", err),
			})
			return
		}
		_ = tmpFile.Close()

		args := []string{"--in", tmpPath}
		switch mode {
		case "validate":
			args = append(args, "--validate")
		case "convert":
			args = append(args, "--to", detectTargetFromInput(req.Input, req.Target))
		case "exchange":
			args = append(args, "--to", detectTargetFromInput(req.Input, req.Target), "--exchange", exchangeURL)
		}

		timeout := run.Timeout
		if timeout <= 0 {
			timeout = 15 * time.Second
		}
		ctx, cancel := context.WithTimeout(r.Context(), timeout)
		defer cancel()

		cmd := exec.CommandContext(ctx, run.BinPath, args...)
		var stdoutBuf, stderrBuf bytes.Buffer
		cmd.Stdout = &stdoutBuf
		cmd.Stderr = &stderrBuf

		start := time.Now()
		err = cmd.Run()
		elapsed := time.Since(start).Milliseconds()

		exitCode := 0
		if err != nil {
			var exitErr *exec.ExitError
			if errors.As(err, &exitErr) {
				exitCode = exitErr.ExitCode()
			} else {
				exitCode = 1
				if stderrBuf.Len() == 0 {
					stderrBuf.WriteString(fmt.Sprintf("Failed to execute %s: %v\n", run.BinPath, err))
				}
			}
		}

		cleanStderr, exchangeBody := splitStderrAndExchangeBody(stderrBuf.String())

		WriteJSON(w, http.StatusOK, RunResponse{
			OK:          exitCode == 0,
			ExitCode:    exitCode,
			DurationMs:  elapsed,
			Command:     "./engine/build/databridge " + strings.Join(args, " "),
			Output:      stdoutBuf.String(),
			Stderr:      cleanStderr,
			ExchangeLog: exchangeBody,
		})
	}
}
