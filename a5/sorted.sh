#!/bin/bash

# $1 = commandline arg 1 = filename (e.g. EmpSorted.csv)
# $2 = commandline arg 2 = column to check sort status (e.g. 1)
if sort -c -s -t, -k$2,$2n $1; then
    echo "Column $2 is sorted."
else
    echo "Column $2 is NOT sorted."
fi