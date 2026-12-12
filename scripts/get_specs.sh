#!/bin/bash
echo "### Machine Specs — $(whoami) ($(date +%Y-%m-%d))"
echo "- **OS / Kernel:** $(uname -srm)"
if command -v lscpu >/dev/null 2>&1; then
    echo "- **CPU Model:** $(lscpu | grep 'Model name' | sed 's/Model name:[[:space:]]*//')"
    echo "- **Cores / Threads:** $(lscpu | grep '^Core(s) per socket:' | awk '{print $4}') physical cores / $(nproc) logical processors"
else
    echo "- **Logical Processors:** $(nproc)"
fi
if command -v free >/dev/null 2>&1; then
    echo "- **RAM:** $(free -h | awk '/^Mem:/ {print $2}')"
fi
echo "- **Compiler:** $(gcc --version | head -n 1)"
echo "- **OpenMP Spec:** $(echo | gcc -fopenmp -dM -E - | grep -i _OPENMP | awk '{print $3}')"
echo "- **L1 Cache Line:** $(getconf LEVEL1_DCACHE_LINESIZE 2>/dev/null || echo '64') bytes"
