# M2 deformation-quality triage (22 poses x regions, generated)

Base: body=13380, rig=Full92 (92 bones), Region weights. Global weight diag: unbound=0, crossSideMass=0.0000, farBound=0.

Attribution thresholds: purity<0.90 => binding; selfInt>0 & purity>=0.90 => geometric interference; areaRatio<0.85 & selfInt==0 => LBS volume loss (DQS candidate); edgeMax>2 => joint placement / LBS stretch.

| region | purity | worstFlipRate (pose) | maxEdge (pose) | minArea (pose) | maxSelfInt (pose) | dominant factor | fix hypothesis |
|---|---|---|---|---|---|---|---|
| shoulder_axilla.L | 0.989 | 0.208 (arms_raised) | 16.74 (arms_raised) | 1.000 (bind) | 124 (arms_raised) | GEOMETRY (interference) | structured topology / collision-aware pose limits; verify selfInt drops |
| elbow.L | 1.000 | 0.601 (arms_raised) | 1.31 (elbow_90) | 0.652 (elbow_120) | 0 () | LBS VOLUME LOSS | DQS/corrective eval (elbow/knee twist); verify areaRatio recovers |
| wrist.L | 1.000 | 0.931 (arms_raised) | 4.54 (wrist_extension) | 0.998 (finger_curl) | 16 (wrist_flexion) | GEOMETRY (finger) | M6 inter-finger separation + joint limits (not subdivision) |
| hip_groin.L | 1.000 | 0.000 () | 1.00 (bind) | 1.000 () | 0 () | OK | no significant defect in tested poses |
| knee.L | 1.000 | 0.222 (basic_squat) | 1.02 (knee_45) | 0.608 (basic_squat) | 0 () | LBS VOLUME LOSS | DQS/corrective eval (elbow/knee twist); verify areaRatio recovers |
| fingers.L | 1.000 | 0.772 (arms_raised) | 3.96 (fist) | 0.941 (fist) | 100 (finger_curl) | GEOMETRY (finger) | M6 inter-finger separation + joint limits (not subdivision) |
| toes.L | 1.000 | 0.582 (basic_squat) | 1.19 (basic_squat) | 1.000 (knee_45) | 0 () | LBS FOLD | corrective / pose-space deformation; verify flipRate drops |
| shoulder_axilla.R | 0.990 | 0.208 (arms_raised) | 16.74 (arms_raised) | 1.000 () | 124 (arms_raised) | GEOMETRY (interference) | structured topology / collision-aware pose limits; verify selfInt drops |
| elbow.R | 1.000 | 0.601 (arms_raised) | 1.31 (elbow_90) | 0.652 (elbow_120) | 0 () | LBS VOLUME LOSS | DQS/corrective eval (elbow/knee twist); verify areaRatio recovers |
| wrist.R | 1.000 | 0.931 (arms_raised) | 4.54 (wrist_extension) | 0.998 (finger_curl) | 16 (wrist_flexion) | GEOMETRY (finger) | M6 inter-finger separation + joint limits (not subdivision) |
| hip_groin.R | 1.000 | 0.000 () | 1.00 (bind) | 1.000 (bind) | 3 (basic_squat) | GEOMETRY (interference) | structured topology / collision-aware pose limits; verify selfInt drops |
| knee.R | 1.000 | 0.222 (basic_squat) | 1.02 (knee_45) | 0.608 (basic_squat) | 0 () | LBS VOLUME LOSS | DQS/corrective eval (elbow/knee twist); verify areaRatio recovers |
| fingers.R | 1.000 | 0.772 (arms_raised) | 3.96 (fist) | 0.941 (fist) | 256 (fist) | GEOMETRY (finger) | M6 inter-finger separation + joint limits (not subdivision) |
| toes.R | 1.000 | 0.582 (basic_squat) | 1.19 (basic_squat) | 1.000 (asymmetric) | 0 () | LBS FOLD | corrective / pose-space deformation; verify flipRate drops |

## DQS-vs-M6 ordering signal

- LBS-volume-loss regions (DQS candidates): 4
- geometric-interference regions (M6/topology): 7
- Recommendation: run M2-DEFORMATION-QUALITY-TRIAGE-02 attribution first (this file); address finger geometry (M6) and elbow/knee volume (DQS) as SEPARATE experiments, ordered by which factor dominates the worst poses. Do not change skinning algorithm and hand topology in the same round.
