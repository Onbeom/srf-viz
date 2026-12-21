#include "support/check.hpp"

int main(int argc, char** argv) { return srf_viz::testing::run_all(argc > 1 ? argv[1] : "") == 0 ? 0 : 1; }
