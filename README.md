@'
# What Broke?

**A C++20 log analysis tool that identifies what changed between normal and faulty system logs.**

When a software system fails, developers often face thousands of log messages. Finding the actual cause manually can be time-consuming.

What Broke? compares logs from before and after a failure and identifies three important changes:

- **NEW:** A log pattern appears that was not present before.
- **SPIKED:** An existing log pattern suddenly becomes much more frequent.
- **MISSING:** An expected log pattern disappears after the failure.

## Features

- Drain-style log template parsing and grouping.
- Log masking to identify recurring message patterns.
- Frequency comparison between normal and faulty logs.
- Sliding-window analysis to identify traffic spikes.
- Anomaly scoring and top-anomaly ranking.
- JSON report generation.
- Synthetic fault and log generation.
- Unit tests using GoogleTest.

## Architecture

```text
                 What Broke?
                      |
             Input Log Files
                      |
                 Log Reader
                      |
                 Log Masker
                      |
                 Drain Parser
                      |
              Event Frequency Analysis
                      |
              Change Detection
                      |
                Anomaly Scoring
                      |
               Top Anomalies
                      |
               JSON Reporting
               