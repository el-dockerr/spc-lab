#pragma once
#include <algorithm>
#include <cmath>

#include "twin/orbit.hpp"

namespace twin {

// Base class for every simulated subsystem (the idea behind ESA's SMP, much simplified)
class Model {
 public:
  virtual ~Model() = default;
  virtual void step(double t, double dt) = 0;
};

class Orbit : public Model {
 public:
  explicit Orbit(State s) : state_(s) {}
  void step(double, double dt) override { state_ = rk4Step(state_, dt); }
  const State& state() const { return state_; }
  // Cylindrical Earth shadow; the Sun is fixed along +x to keep it simple
  bool inEclipse() const {
    return state_.r.x < 0 && std::hypot(state_.r.y, state_.r.z) < kEarthRadius;
  }

 private:
  State state_;
};

class Battery : public Model {
 public:
  Battery(const Orbit& orbit, double capacityWh)
      : orbit_(orbit), capacityWh_(capacityWh), chargeWh_(capacityWh) {}
  void setPayloadOn(bool on) { payloadOn_ = on; }
  bool payloadOn() const { return payloadOn_; }
  double soc() const { return chargeWh_ / capacityWh_; }  // state of charge, 0..1

  void step(double, double dt) override {
    const double solarW = orbit_.inEclipse() ? 0.0 : 60.0;
    const double loadW = 20.0 + (payloadOn_ ? 50.0 : 0.0);  // platform + payload
    chargeWh_ = std::clamp(chargeWh_ + (solarW - loadW) * dt / 3600.0, 0.0, capacityWh_);
  }

 private:
  const Orbit& orbit_;
  double capacityWh_;
  double chargeWh_;
  bool payloadOn_ = false;
};

}  // namespace twin