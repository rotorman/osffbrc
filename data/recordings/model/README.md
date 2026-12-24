# Sample Recordings

The file `ffb_0000.csv` contains a sample recording just over one minute long. It captures data from an MJX10210 1:10 scale buggy driven indoors over low obstacles, equipped with a Waveshare ST3020 serial bus servo and a Daysensor DYZ-100 ±100 N load cell mounted on the steering linkage.

The file `ffb_0001.csv` contains a recording just over half a minute long. For this run, the same buggy was driven more aggressively outdoors on dry, smooth pavement.

For easier inspection, the recorded measurements from `ffb_0000.csv` are plotted below.

## Control Inputs
The first two charts show the control inputs for the steering and throttle channels, respectively:

<a href="/docs/assets/images/sample_steering.png"><img src="/docs/assets/images/sample_steering.png" width="800" alt="Steering Channel Input"></a>

<a href="/docs/assets/images/sample_throttle.png"><img src="/docs/assets/images/sample_throttle.png" width="800" alt="Throttle Channel Input"></a>

## Load Cell Data
Reference measurements from the steering linkage load cell:

<a href="/docs/assets/images/sample_loadcell.png"><img src="/docs/assets/images/sample_loadcell.png" width="800" alt="Reference Load Cell Data"></a>

## Servo Telemetry
The following two diagrams show the Waveshare ST3020 serial bus servo current and load outputs (note that the current output is calculated as bidirectional by applying the sign from the load value):

<a href="/docs/assets/images/sample_servocurrent.png"><img src="/docs/assets/images/sample_servocurrent.png" width="800" alt="Servo Current Output"></a>

<a href="/docs/assets/images/sample_servoload.png"><img src="/docs/assets/images/sample_servoload.png" width="800" alt="Servo Load Output"></a>
