# Golden Architectural Specification (READ-ONLY)

This directory stores the **authoritative, read-only golden architectural specification** for the **K3x Series AI CPU Virtual Platform (`k3x-vp`)**.

- **File:** `k3x_systemc_vcml_qemu_architecture.html`
- **SHA256:** `b9d5b9486bf89918e1e8eb750f5da390965b966832ef30adc406b0d815f28aed`

## Immutability Policy

1. **DO NOT MODIFY** `k3x_systemc_vcml_qemu_architecture.html` without explicit architect approval.
2. `scripts/check_hygiene.sh` and `.githooks/pre-commit` automatically verify the SHA256 checksum against the value above.
3. All machine-readable single-source-of-truth definitions in `specs/` (`memory_map.yaml`, `irq_routing.yaml`, `registers/*.yaml`) and generated documentation in `doc/` MUST remain consistent with this specification.
