import math
import struct
import sys
import time
import can
import cantools

DBC_PATH = "docs/motor_ecu.dbc"
CAN_INTERFACE = "slcan"
CAN_CHANNEL = "COM3"
CAN_BITRATE = 500000
SYSCLK_MHZ = 16.0
NOMINAL_PERIOD_CYC = 160000
RUN_DURATION_S = 10.0

def main():
    label = sys.argv[1] if len(sys.argv) > 1 else "ECU"
    db = cantools.database.load_file(DBC_PATH)
    cmd_def = db.get_message_by_name("TargetSpeed_Cmd")
    status_def = db.get_message_by_name("ECU_Status")

    bus = can.interface.Bus(interface=CAN_INTERFACE, channel=CAN_CHANNEL, bitrate=CAN_BITRATE)
    stats = {}

    try:
        while bus.recv(timeout=0.0) is not None:
            pass

        msg = can.Message(
            arbitration_id=cmd_def.frame_id,
            data=cmd_def.encode({"TargetSpeed_RPM": 60.0}),
            is_extended_id=False,
        )
        tx_task = bus.send_periodic(msg, 0.05)

        t_end = time.monotonic() + RUN_DURATION_S
        try:
            while time.monotonic() < t_end:
                rx = bus.recv(timeout=0.1)
                if not rx:
                    continue
                if rx.arbitration_id == 0x200 and len(rx.data) == 8:
                    p_min, p_max = struct.unpack(">II", rx.data)
                    stats["period_min_cyc"] = p_min
                    stats["period_max_cyc"] = p_max
                elif rx.arbitration_id == 0x201 and len(rx.data) == 8:
                    wcet, lat, var_cyc2 = struct.unpack(">HHf", rx.data)
                    stats["wcet_max_cyc"] = wcet
                    stats["latency_max_cyc"] = lat
                    stats["period_std_cyc"] = math.sqrt(max(0.0, var_cyc2))
                elif rx.arbitration_id == 0x202 and len(rx.data) == 8:
                    m_hwm, c_hwm, s_hwm, heap_min = struct.unpack(">HHHH", rx.data)
                    stats["motor_hwm_words"] = m_hwm
                    stats["comms_hwm_words"] = c_hwm
                    stats["status_hwm_words"] = s_hwm
                    stats["min_free_heap_bytes"] = heap_min
                elif rx.arbitration_id == status_def.frame_id:
                    decoded = status_def.decode(rx.data)
                    stats["last_rpm"] = decoded["ActualSpeed_RPM"]
                    stats["last_faults"] = decoded["FaultFlags"]
        finally:
            tx_task.stop()
            stop_msg = can.Message(
                arbitration_id=cmd_def.frame_id,
                data=cmd_def.encode({"TargetSpeed_RPM": 0.0}),
                is_extended_id=False,
            )
            stop_task = bus.send_periodic(stop_msg, 0.05)
            time.sleep(0.3)
            stop_task.stop()
    finally:
        bus.shutdown()

    if "period_min_cyc" not in stats or "wcet_max_cyc" not in stats:
        print(f"[{label}] ERROR: Missing benchmark frames! Captured: {stats}")
        sys.exit(1)

    p_min = stats["period_min_cyc"]
    p_max = stats["period_max_cyc"]
    p2p_cyc = p_max - p_min
    std_cyc = stats["period_std_cyc"]
    wcet = stats["wcet_max_cyc"]
    lat = stats["latency_max_cyc"]

    print(f"\n=== BENCHMARK RESULTS: {label} (10 s @ 60 RPM) ===")
    print(f"Last RPM / Faults   : {stats.get('last_rpm', 0.0):.2f} RPM / 0x{stats.get('last_faults', 0):02X}")
    print(f"Period Min          : {p_min} cyc ({p_min / SYSCLK_MHZ:.2f} us)")
    print(f"Period Max          : {p_max} cyc ({p_max / SYSCLK_MHZ:.2f} us)")
    print(f"Peak-to-Peak Jitter : {p2p_cyc} cyc ({p2p_cyc / SYSCLK_MHZ:.2f} us)")
    print(f"Period Std Dev      : {std_cyc:.2f} cyc ({std_cyc / SYSCLK_MHZ:.2f} us)")
    print(f"Motor Task WCET     : {wcet} cyc ({wcet / SYSCLK_MHZ:.2f} us)")
    print(f"Wakeup Latency Max  : {lat} cyc ({lat / SYSCLK_MHZ:.2f} us)")
    print(f"Stack HWM (Motor)   : {stats['motor_hwm_words']} words free ({stats['motor_hwm_words']*4} B free / {(256 - stats['motor_hwm_words'])*4} B used)")
    print(f"Stack HWM (Comms)   : {stats['comms_hwm_words']} words free ({stats['comms_hwm_words']*4} B free / {(256 - stats['comms_hwm_words'])*4} B used)")
    print(f"Stack HWM (Status)  : {stats['status_hwm_words']} words free ({stats['status_hwm_words']*4} B free / {(256 - stats['status_hwm_words'])*4} B used)")
    print(f"Min Free Heap       : {stats['min_free_heap_bytes']} B (of 16384 B)")

if __name__ == "__main__":
    main()