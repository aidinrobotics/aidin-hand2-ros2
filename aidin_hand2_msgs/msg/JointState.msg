# One value per joint, in the hand model's joint order, passive joints included
float64[] position_rad
float64[] velocity_rad_s
float64[] effort_nm       # estimated from the motor current, NaN on a passive joint
