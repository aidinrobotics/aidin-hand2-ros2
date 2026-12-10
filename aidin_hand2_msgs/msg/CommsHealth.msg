# Values for receive_status and transmit_status
#   INACTIVE   not arrived since connect, or not sending outside Running
#   LOST       received frames only: nothing for more than 100 ms after they had started
#   FAILED     the command only: a send failed and faulted the hand with E404
uint8 COMMS_INACTIVE=0
uint8 COMMS_OK=1
uint8 COMMS_LOST=2
uint8 COMMS_FAILED=3

# One per received frame, in the hand model's frame order
uint8[] receive_status
float32[] receive_interval_ms    # between the last two arrivals, NaN unless receive_status is OK

# One per transmitted frame
uint8[] transmit_status
float32[] transmit_interval_ms   # between the last two accepted sends, NaN unless transmit_status is OK
