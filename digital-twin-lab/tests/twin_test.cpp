#include <gtest/gtest.h>

#include <cmath>
#include <numbers>

#include "twin/ccsds.hpp"
#include "twin/model.hpp"

using namespace twin;

TEST(Orbit, CircularOrbitKeepsItsRadius) {
  State s = circularOrbit(500e3);
  const double r0 = s.r.norm();
  for (int i = 0; i < 6000; ++i) s = rk4Step(s, 1.0);  // 100 minutes
  EXPECT_NEAR(s.r.norm(), r0, 1.0);                     // within 1 m
}

TEST(Orbit, EnergyIsConserved) {
  State s = circularOrbit(500e3);
  const double e0 = energy(s);
  for (int i = 0; i < 6000; ++i) s = rk4Step(s, 10.0);  // about 10 orbits
  EXPECT_NEAR(energy(s) / e0, 1.0, 1e-8);
}

TEST(Orbit, PeriodMatchesKeplersThirdLaw) {
  State s = circularOrbit(500e3);
  const double r = s.r.norm();
  const double period = 2 * std::numbers::pi * std::sqrt(r * r * r / kMu);  // about 5,677 s
  const double dt = period / 6000;
  for (int i = 0; i < 6000; ++i) s = rk4Step(s, dt);
  EXPECT_NEAR(s.r.x, r, 1.0);  // back where it started, within 1 m
  EXPECT_NEAR(s.r.y, 0.0, 1.0);
}

TEST(Battery, DrainsInEclipseWithPayloadOn) {
  Orbit orbit(State{{-(kEarthRadius + 500e3), 0, 0}, {0, -7600, 0}});  // behind Earth
  Battery battery(orbit, 100.0);
  battery.setPayloadOn(true);
  battery.step(0, 3600);  // one hour at 70 W, no sunlight
  EXPECT_NEAR(battery.soc(), 0.30, 1e-9);
}

TEST(Ccsds, RoundTrip) {
  const std::vector<uint8_t> data{1, 2, 3};
  const auto bytes = ccsds::encode({true, 100, 42}, data);
  ASSERT_EQ(bytes.size(), 9u);
  EXPECT_EQ(bytes[0], 0x10);  // version 0, type 1 (telecommand), APID high bits 000
  EXPECT_EQ(bytes[1], 0x64);  // APID low byte: 100
  const auto p = ccsds::decode(bytes);
  ASSERT_TRUE(p);
  EXPECT_TRUE(p->header.isTelecommand);
  EXPECT_EQ(p->header.apid, 100);
  EXPECT_EQ(p->header.seqCount, 42);
  EXPECT_EQ(p->data, data);
}

TEST(Ccsds, RejectsWrongLength) {
  auto bytes = ccsds::encode({false, 7, 0}, std::vector<uint8_t>{9});
  bytes.push_back(0);  // one byte too many
  EXPECT_FALSE(ccsds::decode(bytes));
}