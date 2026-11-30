# H1/H2 shoulder motion-sharing verification (generated)

Baseline = pure upper_arm abduction. H1 = clavicle/scapula share fraction of elevation. H2 = glenohumeral capped at 120 deg, scapula compensates beyond. Same target elevation; test-pose input only (production rig unchanged).

## target abduction 90 deg

| config | upper_arm | clavicle | scapula | axFlips | flipRate | edgeMax | edgeP99 | areaRatio | selfInt | wristY_L |
|---|---|---|---|---|---|---|---|---|---|---|
| before | 90.0 | 0.0 | 0.0 | 18 | 0.125 | 12.75 | 9.02 | 1.185 | 126 | 0.787 |
| H1_clav10_scap20 | 63.0 | 9.0 | 18.0 | 16 | 0.111 | 19.58 | 13.87 | 1.308 | 32 | 0.779 |
| H1_scap30 | 63.0 | 0.0 | 27.0 | 15 | 0.104 | 18.59 | 12.97 | 1.272 | 32 | 0.748 |
| H1_scap50 | 45.0 | 0.0 | 45.0 | 14 | 0.097 | 22.09 | 15.34 | 1.319 | 8 | 0.716 |
| H2_limit120 | 90.0 | 0.0 | 0.0 | 18 | 0.125 | 12.75 | 9.02 | 1.185 | 126 | 0.787 |

## target abduction 120 deg

| config | upper_arm | clavicle | scapula | axFlips | flipRate | edgeMax | edgeP99 | areaRatio | selfInt | wristY_L |
|---|---|---|---|---|---|---|---|---|---|---|
| before | 120.0 | 0.0 | 0.0 | 24 | 0.167 | 15.26 | 10.72 | 1.251 | 268 | 0.891 |
| H1_clav10_scap20 | 84.0 | 12.0 | 24.0 | 24 | 0.167 | 25.17 | 17.75 | 1.411 | 87 | 0.887 |
| H1_scap30 | 84.0 | 0.0 | 36.0 | 24 | 0.167 | 23.36 | 16.20 | 1.366 | 88 | 0.847 |
| H1_scap50 | 60.0 | 0.0 | 60.0 | 20 | 0.139 | 27.95 | 19.30 | 1.404 | 40 | 0.801 |
| H2_limit120 | 120.0 | 0.0 | 0.0 | 24 | 0.167 | 15.26 | 10.72 | 1.251 | 268 | 0.891 |

## target abduction 150 deg

| config | upper_arm | clavicle | scapula | axFlips | flipRate | edgeMax | edgeP99 | areaRatio | selfInt | wristY_L |
|---|---|---|---|---|---|---|---|---|---|---|
| before | 150.0 | 0.0 | 0.0 | 30 | 0.208 | 16.74 | 11.70 | 1.292 | 248 | 0.897 |
| H1_clav10_scap20 | 105.0 | 15.0 | 30.0 | 30 | 0.208 | 29.80 | 20.99 | 1.526 | 218 | 0.904 |
| H1_scap30 | 105.0 | 0.0 | 45.0 | 28 | 0.194 | 27.00 | 18.66 | 1.473 | 212 | 0.858 |
| H1_scap50 | 75.0 | 0.0 | 75.0 | 32 | 0.222 | 32.63 | 22.44 | 1.508 | 66 | 0.801 |
| H2_limit120 | 120.0 | 0.0 | 30.0 | 28 | 0.194 | 23.71 | 16.43 | 1.427 | 356 | 0.879 |

## target abduction 180 deg

| config | upper_arm | clavicle | scapula | axFlips | flipRate | edgeMax | edgeP99 | areaRatio | selfInt | wristY_L |
|---|---|---|---|---|---|---|---|---|---|---|
| before | 180.0 | 0.0 | 0.0 | 32 | 0.222 | 17.07 | 11.88 | 1.307 | 1128 | 0.802 |
| H1_clav10_scap20 | 126.0 | 18.0 | 36.0 | 32 | 0.222 | 33.19 | 23.39 | 1.670 | 1196 | 0.828 |
| H1_scap30 | 126.0 | 0.0 | 54.0 | 31 | 0.215 | 29.34 | 20.21 | 1.587 | 1110 | 0.782 |
| H1_scap50 | 90.0 | 0.0 | 90.0 | 39 | 0.271 | 35.89 | 24.61 | 1.628 | 709 | 0.717 |
| H2_limit120 | 120.0 | 0.0 | 60.0 | 29 | 0.201 | 30.58 | 21.05 | 1.604 | 1014 | 0.774 |

