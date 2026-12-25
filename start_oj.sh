#!/usr/bin/env bash
set -e

ROOT_DIR="$(cd "$(dirname "$0")" && pwd)"
BUILD_DIR="$ROOT_DIR/build"
RPC_BUILD="$BUILD_DIR/pulserpc_build"

if [ ! -x "$BUILD_DIR/oj_server" ]; then
  echo "Building PulseOJ..."
  cmake -S "$ROOT_DIR" -B "$BUILD_DIR" -DCMAKE_BUILD_TYPE=Release
  cmake --build "$BUILD_DIR" -j4
fi

cleanup() {
  echo ""
  echo "Stopping PulseOJ distributed cluster..."
  kill $PID_OJ $PID_W2 $PID_W1 $PID_WEB $PID_CFG $PID_BROKER $PID_REG 2>/dev/null || true
  pkill -f "registry_server|topic_broker_server|config_server|config_web_gateway|compile_worker|oj_server" 2>/dev/null || true
  wait 2>/dev/null || true
  echo "Stopped."
}
trap cleanup HUP INT TERM EXIT

pkill -f "registry_server|topic_broker_server|config_server|config_web_gateway|compile_worker|oj_server" 2>/dev/null || true
sleep 0.2

"$RPC_BUILD/registry_server" >/tmp/pulseoj_reg.log 2>&1 &
PID_REG=$!
"$RPC_BUILD/topic_broker_server" >/tmp/pulseoj_broker.log 2>&1 &
PID_BROKER=$!
sleep 0.4

"$RPC_BUILD/config_server" 9101 /tmp/pulseoj_cfg.json >/tmp/pulseoj_cfg.log 2>&1 &
PID_CFG=$!
sleep 0.3

(cd "$ROOT_DIR/compile_server" && exec "$BUILD_DIR/compile_worker" 9201 127.0.0.1 8080 2 4 >/tmp/pulseoj_w1.log 2>&1) &
PID_W1=$!
(cd "$ROOT_DIR/compile_server" && exec "$BUILD_DIR/compile_worker" 9202 127.0.0.1 8080 2 4 >/tmp/pulseoj_w2.log 2>&1) &
PID_W2=$!
sleep 0.4

"$RPC_BUILD/config_web_gateway" 8085 127.0.0.1 8080 127.0.0.1 7070 >/tmp/pulseoj_cfgweb.log 2>&1 &
PID_WEB=$!

echo "============================================================"
echo " PulseOJ Distributed Cluster Started!"
echo "   OJ Web Portal         : http://localhost:8081"
echo "   PulseConfig Console   : http://localhost:8085"
echo "   RegistryServer        : 127.0.0.1:8080"
echo "   TopicBroker           : 127.0.0.1:7070"
echo "   CompileWorkers        : 127.0.0.1:9201, 127.0.0.1:9202"
echo " Tip: In PulseConfig (8085), set 'oj.maintenance_mode' = 'true'"
echo "      to hot-toggle OJ maintenance mode without restarting!"
echo " Press Ctrl+C to stop all services."
echo "============================================================"

cd "$ROOT_DIR/oj_server"
"$BUILD_DIR/oj_server" 8081 127.0.0.1 8080 127.0.0.1 7070 &
PID_OJ=$!
wait $PID_OJ
