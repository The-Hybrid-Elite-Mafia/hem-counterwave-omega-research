# Synthetic development results

Five seeds per condition. Positive improvement means lower mean squared error against the known reference. Clean cases show changes only.

|Condition|Method|Changed files|Median improvement dB|Worst dB|Median RMS change|Median attack RMS change|
|---|---|---:|---:|---:|---:|---:|
|tones|power|0/5|—|—|0|0|
|tones|local|0/5|—|—|0|0|
|hats|power|2/5|—|—|0|0|
|hats|local|2/5|—|—|0|0|
|wash|power|5/5|—|—|0.00119751|2.57328e-08|
|wash|local|5/5|—|—|0.000676572|1.78413e-08|
|low|power|5/5|0.357|0.341|0.000303176|2.9823e-09|
|low|local|5/5|0.067|0.065|0.000149493|2.39835e-09|
|high|power|5/5|0.551|0.546|0.00104735|1.97102e-08|
|high|local|5/5|0.421|0.420|0.00080944|1.98294e-08|
|texture|power|5/5|—|—|0.00104735|1.97102e-08|
|texture|local|5/5|—|—|0.00080944|1.98294e-08|
|overlap|power|5/5|0.582|0.575|0.00159442|2.26023e-07|
|overlap|local|5/5|0.428|0.427|0.00107051|3.40722e-07|
