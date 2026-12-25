# Computing Unit (Cluster A/B X100 + Cluster C/D A100)

6-core heterogeneous RISC-V 64-bit AP cluster:

- **Cluster A & B:** 2× X100 Big Cores (`RV64GCVBH`, 64 KB L1I, 64 KB L1D, 4 MB L2 each, `DerivO3CPU` in gem5).
- **Cluster C & D:** 4× A100 Efficiency Cores (`RV64GCVB`, 32 KB L1I, 32 KB L1D, 1 MB L2 + 1.5 MB TCM per cluster, `MinorCPU` in gem5).
- **Memory Mapping:** Cluster C TCM at `0x0040_0000` (1.5 MB), Cluster D TCM at `0x0058_0000` (1.5 MB), LPDDR4x/5 at `0x8000_0000`.
