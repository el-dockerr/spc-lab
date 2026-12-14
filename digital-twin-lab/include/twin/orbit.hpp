#pragma once
#include <cmath>

namespace twin {

constexpr double kMu = 3.986004418e14;   // Earth's gravitational parameter [m^3/s^2]
constexpr double kEarthRadius = 6371e3;  // mean Earth radius [m]

struct Vec3 {
  double x{}, y{}, z{};
  Vec3 operator+(const Vec3& o) const { return {x + o.x, y + o.y, z + o.z}; }
  Vec3 operator*(double s) const { return {x * s, y * s, z * s}; }
  double norm() const { return std::sqrt(x * x + y * y + z * z); }
};

struct State {
  Vec3 r;  // position in an Earth-centred inertial frame [m]
  Vec3 v;  // velocity [m/s]
};

// Two-body gravity: a = -mu * r / |r|^3
inline Vec3 gravity(const Vec3& r) {
  const double n = r.norm();
  return r * (-kMu / (n * n * n));
}

// One classic Runge-Kutta 4 step of dt seconds
inline State rk4Step(const State& s, double dt) {
  auto deriv = [](const State& st) { return State{st.v, gravity(st.r)}; };
  auto shift = [](const State& a, const State& d, double h) {
    return State{a.r + d.r * h, a.v + d.v * h};
  };
  const State k1 = deriv(s);
  const State k2 = deriv(shift(s, k1, dt / 2));
  const State k3 = deriv(shift(s, k2, dt / 2));
  const State k4 = deriv(shift(s, k3, dt));
  return State{s.r + (k1.r + k2.r * 2 + k3.r * 2 + k4.r) * (dt / 6),
               s.v + (k1.v + k2.v * 2 + k3.v * 2 + k4.v) * (dt / 6)};
}

// Specific orbital energy, constant in the two-body problem [J/kg]
inline double energy(const State& s) {
  const double v = s.v.norm();
  return v * v / 2 - kMu / s.r.norm();
}

inline State circularOrbit(double altitude) {
  const double r = kEarthRadius + altitude;
  return State{{r, 0, 0}, {0, std::sqrt(kMu / r), 0}};
}

}  // namespace twin