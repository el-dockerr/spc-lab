#include <arpa/inet.h>
#include <fcntl.h>
#include <netinet/in.h>
#include <sys/socket.h>
#include <unistd.h>

#include <bit>
#include <chrono>
#include <cstdio>
#include <thread>
#include <vector>

#include "twin/ccsds.hpp"
#include "twin/model.hpp"

using namespace twin;

static void putF64(std::vector<uint8_t>& out, double v) {  // big-endian, like the wire
  const auto bits = std::bit_cast<uint64_t>(v);
  for (int i = 7; i >= 0; --i) out.push_back(static_cast<uint8_t>(bits >> (8 * i)));
}

int main() {
  // UDP: telecommands in on port 5001, telemetry out to the ground station on 127.0.0.1:5000
  const int sock = socket(AF_INET, SOCK_DGRAM, 0);
  sockaddr_in local{};
  local.sin_family = AF_INET;
  local.sin_port = htons(5001);
  local.sin_addr.s_addr = htonl(INADDR_ANY);
  if (bind(sock, reinterpret_cast<sockaddr*>(&local), sizeof local) != 0) { std::perror("bind"); return 1; }
  fcntl(sock, F_SETFL, O_NONBLOCK);
  sockaddr_in ground{};
  ground.sin_family = AF_INET;
  ground.sin_port = htons(5000);
  inet_pton(AF_INET, "127.0.0.1", &ground.sin_addr);

  Orbit orbit(circularOrbit(500e3));                   // 500 km circular LEO
  Battery battery(orbit, 100.0);                       // 100 Wh battery
  const std::vector<Model*> models{&orbit, &battery};  // stepped in this order every tick

  const double dt = 1.0;  // simulation step [s]
  int timeScale = 60;     // simulated seconds per wall-clock second
  double t = 0;
  uint16_t seq = 0;
  auto next = std::chrono::steady_clock::now();

  while (true) {
    // 1. Read all pending telecommands
    uint8_t buf[256];
    ssize_t n;
    while ((n = recv(sock, buf, sizeof buf, 0)) > 0) {
      const auto tc = ccsds::decode({buf, static_cast<size_t>(n)});
      if (!tc || !tc->header.isTelecommand) continue;
      const uint8_t cmd = tc->data[0];
      if (cmd == 1) battery.setPayloadOn(true);
      if (cmd == 2) battery.setPayloadOn(false);
      if (cmd == 3 && tc->data.size() > 1) timeScale = tc->data[1];
      std::printf("TC %u accepted at t=%.0f s\n", cmd, t);
    }
    // 2. Advance the simulation: timeScale fixed steps
    for (int i = 0; i < timeScale; ++i, t += dt)
      for (Model* m : models) m->step(t, dt);
    // 3. Housekeeping telemetry: time, position, altitude, battery, status flags
    const State& s = orbit.state();
    std::vector<uint8_t> data;
    for (double v : {t, s.r.x, s.r.y, s.r.z, (s.r.norm() - kEarthRadius) / 1e3, battery.soc()})
      putF64(data, v);
    data.push_back(static_cast<uint8_t>((battery.payloadOn() ? 1 : 0) | (orbit.inEclipse() ? 2 : 0)));
    const auto tm = ccsds::encode({false, 100, seq++}, data);
    sendto(sock, tm.data(), tm.size(), 0, reinterpret_cast<sockaddr*>(&ground), sizeof ground);
    // 4. Real-time pacing: one cycle per wall-clock second, without drift
    next += std::chrono::seconds(1);
    std::this_thread::sleep_until(next);
  }
}