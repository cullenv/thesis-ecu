import time
import can
import cantools
import pytest

DBC_PATH = "docs/motor_ecu.dbc"

CAN_INTERFACE = "slcan"
CAN_CHANNEL = "COM3"          # Check Windows Device Manager -> Ports (COM & LPT)
CAN_BITRATE = 500000

TARGET_RPM = 60.0             # Matches your bench test range
TOLERANCE_RPM = 6.0           # +/- 10%
CONVERGENCE_DEADLINE_S = 3.0
STOP_THRESHOLD_RPM = 5.0


@pytest.fixture(scope="module")
def db():
    return cantools.database.load_file(DBC_PATH)


@pytest.fixture(scope="module")
def bus():
    b = can.interface.Bus(
        interface=CAN_INTERFACE, channel=CAN_CHANNEL, bitrate=CAN_BITRATE
    )
    yield b
    b.shutdown()


def drain_rx(bus):
    while bus.recv(timeout=0.0) is not None:
        pass


def send_target_periodic(bus, db, rpm, period_s=0.05):
    cmd_def = db.get_message_by_name("TargetSpeed_Cmd")
    payload = cmd_def.encode({"TargetSpeed_RPM": rpm})
    msg = can.Message(
        arbitration_id=cmd_def.frame_id, data=payload, is_extended_id=False
    )
    return bus.send_periodic(msg, period_s)


def test_speed_convergence(bus, db):
    status_def = db.get_message_by_name("ECU_Status")
    drain_rx(bus)

    tx_task = send_target_periodic(bus, db, TARGET_RPM)
    converged = False
    last_rpm = None
    last_faults = None

    try:
        deadline = time.monotonic() + CONVERGENCE_DEADLINE_S
        while time.monotonic() < deadline:
            rx = bus.recv(timeout=0.2)
            if rx and rx.arbitration_id == status_def.frame_id:
                decoded = status_def.decode(rx.data)
                last_rpm = decoded["ActualSpeed_RPM"]
                last_faults = decoded["FaultFlags"]
                if abs(last_rpm - TARGET_RPM) <= TOLERANCE_RPM and last_faults == 0:
                    converged = True
                    break
    finally:
        tx_task.stop()
        # Safely command 0 RPM before exiting
        stop_task = send_target_periodic(bus, db, 0.0)
        time.sleep(0.2)
        stop_task.stop()

    assert converged, (
        f"Did not converge to {TARGET_RPM}±{TOLERANCE_RPM} RPM in "
        f"{CONVERGENCE_DEADLINE_S}s (last={last_rpm}, faults={last_faults})"
    )


def test_rx_timeout_failsafe(bus, db):
    status_def = db.get_message_by_name("ECU_Status")
    drain_rx(bus)

    # Spin up briefly, then intentionally cut off CAN commands
    tx_task = send_target_periodic(bus, db, TARGET_RPM)
    time.sleep(0.5)
    tx_task.stop()

    timeout_fault_seen = False
    motor_stopped = False
    deadline = time.monotonic() + 2.0

    while time.monotonic() < deadline:
        rx = bus.recv(timeout=0.2)
        if rx and rx.arbitration_id == status_def.frame_id:
            decoded = status_def.decode(rx.data)
            if decoded["FaultFlags"] & 0x01:
                timeout_fault_seen = True
            if timeout_fault_seen and abs(decoded["ActualSpeed_RPM"]) <= STOP_THRESHOLD_RPM:
                motor_stopped = True
                break

    assert timeout_fault_seen, "RX timeout fault bit (0x01) was never set"
    assert motor_stopped, "Motor did not decelerate below stop threshold after RX timeout"