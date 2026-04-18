#!/bin/bash

set -e

PROJECT_DIR="$(cd "$(dirname "${BASH_SOURCE[0]}")" && pwd)"
SENDER_DIR="$PROJECT_DIR/sender"
SENDER_BUILD_DIR="$SENDER_DIR/build"

echo "=== Touch LCD System Monitor Build Script ==="
echo "Project directory: $PROJECT_DIR"
echo ""

check_deps() {
    echo "Checking build dependencies..."
    
    MISSING=()
    
    if ! command -v g++ &> /dev/null; then
        MISSING+=("g++")
    fi
    
    if ! command -v cmake &> /dev/null; then
        MISSING+=("cmake")
    fi
    
    if ! command -v arduino-cli &> /dev/null; then
        MISSING+=("arduino-cli")
    fi
    
    if [ ${#MISSING[@]} -gt 0 ]; then
        echo "Missing dependencies: ${MISSING[*]}"
        echo ""
        echo "Install with:"
        echo "  sudo apt-get install ${MISSING[*]}"
        return 1
    fi
    
    echo "All dependencies found!"
    return 0
}

build_sender() {
    echo "Building sender..."
    
    mkdir -p "$SENDER_BUILD_DIR"
    cd "$SENDER_BUILD_DIR"
    
    cmake .. -DCMAKE_BUILD_TYPE=Release
    
    make -j$(nproc)
    
    echo ""
    echo "Sender build successful!"
    echo "Executable: $SENDER_BUILD_DIR/sys_monitor_sender"
}

install_service() {
    if [ "$EUID" -ne 0 ]; then
        echo "Error: Installing systemd service requires root privileges."
        echo "Run with sudo: sudo $0 install-service"
        return 1
    fi
    
    if [ ! -f "$SENDER_BUILD_DIR/sys_monitor_sender" ]; then
        echo "Error: Sender not built. Run ./startup.sh build-sender first."
        return 1
    fi
    
    echo "Installing systemd service..."
    
    cp "$SENDER_BUILD_DIR/sys_monitor_sender" /usr/local/bin/
    
    cat > /etc/systemd/system/touchlcd-monitor.service << 'EOF'
[Unit]
Description=Touch LCD System Monitor Sender
After=dev-ttyACM0.device
Requires=dev-ttyACM0.device

[Service]
Type=simple
ExecStart=/usr/local/bin/sys_monitor_sender -p /dev/ttyACM0
Restart=always
RestartSec=5
StandardOutput=journal
StandardError=journal

[Install]
WantedBy=multi-user.target
EOF

    systemctl daemon-reload
    systemctl enable touchlcd-monitor.service
    
    echo ""
    echo "Service installed successfully!"
    echo "Start with: sudo systemctl start touchlcd-monitor"
    echo "Check status: sudo systemctl status touchlcd-monitor"
    echo "View logs: sudo journalctl -u touchlcd-monitor -f"
}

uninstall_service() {
    if [ "$EUID" -ne 0 ]; then
        echo "Error: Removing systemd service requires root privileges."
        echo "Run with sudo: sudo $0 uninstall-service"
        return 1
    fi
    
    echo "Removing systemd service..."
    systemctl stop touchlcd-monitor.service 2>/dev/null || true
    systemctl disable touchlcd-monitor.service 2>/dev/null || true
    rm -f /etc/systemd/system/touchlcd-monitor.service
    rm -f /usr/local/bin/sys_monitor_sender
    systemctl daemon-reload
    
    echo "Service removed."
}

start_service() {
    if [ "$EUID" -ne 0 ]; then
        echo "Error: Starting service requires root privileges."
        echo "Run with sudo: sudo systemctl start touchlcd-monitor"
        return 1
    fi
    
    systemctl start touchlcd-monitor.service
    systemctl status touchlcd-monitor.service
}

flash() {
    echo "Flashing ESP32 device..."
    
    if ! command -v arduino-cli &> /dev/null; then
        echo "Error: arduino-cli not found. Install it first."
        return 1
    fi
    
    cd "$PROJECT_DIR"
    
    echo "Compiling sketch..."
    arduino-cli compile -b esp32:esp32:waveshare_esp32_s3_lcd_169 TouchAnalyzer/TouchAnalyzer.ino
    
    echo "Uploading to device..."
    arduino-cli upload -p /dev/ttyACM0 -b esp32:esp32:waveshare_esp32_s3_lcd_169 TouchAnalyzer/TouchAnalyzer.ino
    
    echo "Flash complete!"
}

run_sender() {
    if [ ! -f "$SENDER_BUILD_DIR/sys_monitor_sender" ]; then
        echo "Sender not built. Run ./startup.sh build-sender first."
        return 1
    fi
    
    SERIAL_PORT="/dev/ttyACM0"
    
    while [[ $# -gt 0 ]]; do
        case "$1" in
            -p)
                SERIAL_PORT="$2"
                shift 2
                ;;
            *)
                shift
                ;;
        esac
    done
    
    echo "Starting sender..."
    echo "Sending to: $SERIAL_PORT"
    echo "Press Ctrl+C to quit"
    echo ""
    
    "$SENDER_BUILD_DIR/sys_monitor_sender" -p "$SERIAL_PORT"
}

clean() {
    echo "Cleaning build..."
    rm -rf "$SENDER_BUILD_DIR"
    echo "Clean complete!"
}

usage() {
    echo "Usage: $0 <command>"
    echo ""
    echo "Commands:"
    echo "  build-sender       - Build the USB sender (Rock 5B+ side)"
    echo "  flash              - Compile and flash ESP32 (Waveshare device)"
    echo "  run-sender         - Run sender in foreground"
    echo "  install-service    - Install and enable systemd service (requires sudo)"
    echo "  uninstall-service  - Remove systemd service (requires sudo)"
    echo "  start-service      - Start the systemd service (requires sudo)"
    echo "  clean              - Clean build artifacts"
    echo ""
    echo "Run options:"
    echo "  ./startup.sh run-sender -p /dev/ttyACM0  # Send to custom port"
    echo ""
    echo "Systemd service commands:"
    echo "  sudo systemctl start touchlcd-monitor    # Start service"
    echo "  sudo systemctl stop touchlcd-monitor     # Stop service"
    echo "  sudo systemctl status touchlcd-monitor   # Check status"
    echo "  sudo journalctl -u touchlcd-monitor -f  # View logs"
}

case "${1:-help}" in
    build-sender)
        check_deps
        build_sender
        ;;
    flash)
        flash
        ;;
    run-sender)
        run_sender "${@:2}"
        ;;
    install-service)
        install_service
        ;;
    uninstall-service)
        uninstall_service
        ;;
    start-service)
        start_service
        ;;
    clean)
        clean
        ;;
    *)
        usage
        ;;
esac
