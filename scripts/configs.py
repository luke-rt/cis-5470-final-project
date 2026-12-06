# Shared by the benchmark runner and metrics reporter. Add ablations here.
CONFIGS = {
    "full": "interval<stats>",
    "no-refine": "interval<stats;no-refine>",
    "no-pointers": "interval<stats;no-pointers>",
    "no-const-heap": "interval<stats;no-const-heap>",
    "no-narrow": "interval<stats;no-narrow>",
    "no-subobject": "interval<stats;no-subobject>",
    "no-interproc": "interval<stats;no-interproc>",
}
