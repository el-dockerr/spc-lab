my little digital twin lab for satellite simulation and testing

cmake -B build -DCMAKE_BUILD_TYPE=Debug
cmake --build build -j
ctest --test-dir build --output-on-failure     # 6 tests pass

./build/twin                                   # terminal 1: the satellite
python3 ground.py                              # terminal 2: the ground station
# type: on         payload on, watch the battery drain
# type: scale 200  200 s per second, watch eclipses come and go every orbit (about 95 min)
# type: off

ground.py make use of the following commands:
    on          # turn payload on
    off         # turn payload off
    scale x     # scale time by x seconds

It simulates a satellite in orbit and a ground station that can control the satellite's payload and time scaling. The simulation allows for testing various scenarios, such as battery drain when the payload is on and observing eclipses during the satellite's orbit.
Makes use of CCSDS Space Packet (CCSDS 133.0-B) for simulation of satellite telemetry and command packets. The ground station can send commands to the satellite and receive telemetry data, allowing for a realistic testing environment for satellite operations.