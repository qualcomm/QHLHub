# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear
import os
import argparse
import sys
import importlib.util
from dictionary_kernels import dict_kernels

if 'HEXAGON_SDK_ROOT' not in os.environ:
    print("ERROR: HEXAGON_SDK_ROOT environment variable not set")
    exit(255)

HEXAGON_SDK_ROOT = os.environ.get('HEXAGON_SDK_ROOT')

SCALAR_TESTS_LOCATION = os.path.join(HEXAGON_SDK_ROOT, 'libs', 'qhl', 'tests')
VECTOR_TESTS_LOCATION = os.path.join(HEXAGON_SDK_ROOT, 'libs', 'qhl','tests')

SCALAR_TEST_SCRIPT = os.path.join(SCALAR_TESTS_LOCATION, 'run_tests_dsp.py')
VECTOR_TEST_SCRIPT = os.path.join(VECTOR_TESTS_LOCATION, 'run_tests_dsp_hvx.py')



sys.path.append(SCALAR_TESTS_LOCATION)
sys.path.append(VECTOR_TESTS_LOCATION)


def load_module(module_name, file_path):
    spec = importlib.util.spec_from_file_location(module_name, file_path)
    module = importlib.util.module_from_spec(spec)
    spec.loader.exec_module(module)
    return module

# arguments parser
def common_args(parser):
    parser.add_argument("--arch", required=True, dest='arch_version', choices=["v68","v69","v73","v75","v79","v81","v85"], help='Specify arch Versions of DSP')
    parser.add_argument("--sim", action='store_true', dest='run_sim', help='Run the tests on the simulator')
    parser.add_argument("--clean", action='store_true', dest='clean_build', help='Clean the build')
    parser.add_argument("--benchmark", dest="run_benchmark", action='store_true', help= "Run only the benchmark tests")
    parser.add_argument("--test", type=str, dest= "test", help="Run either a library or a single test")
    parser.add_argument("--domain", type=int, default=3, dest = "domain", help="Specify the domain on which test needs to be run")
    parser.add_argument("--unsigned-pd", type=int, choices=[0,1], dest = "unsigned_pd", help = "specify to run test on unsigned PD")
    parser.add_argument("--hvx", dest='run_on_hvx', action='store_true', help="Build and run only the HVX testcases")
    parser.add_argument("--LE", dest="linux_env", action="store_true", help="Use if device HLOS is Linux Embedded. Do not use with Linux Android.")
    parser.add_argument("--thread", dest='num_of_threads', help="Specify the number of threads to run kernels")

def run_lib_tests(module, lib, benchmark=False, sim=False):
    if module.run_sub_lib(lib, benchmark, sim) != 0:
        sys.exit(1)

def run_single_test(module, test_name, test_type, benchmark=False, sim=False):
    if sim:
        if module.run_single_test_on_simulator(test_name, test_type, benchmark) != 0:
            sys.exit(1)
    else:
        if module.run_single_test(test_name, test_type, benchmark) != 0:
            sys.exit(1)


def set_thread_environment(thread_count):
    if thread_count is not None:
        try:
            threads = int(thread_count)
            os.environ['QHL_WP_NUM_THREADS'] = str(threads)
            print(f"[INFO] Thread configuration: QHL_WP_NUM_THREADS={threads}")
        except (ValueError, TypeError):
            print(f"[ERROR] Invalid thread count: {thread_count}. Must be an integer.")
            print(f"[INFO] Using default thread configuration (1 thread)")
            if 'QHL_WP_NUM_THREADS' in os.environ:
                del os.environ['QHL_WP_NUM_THREADS']

def main():
    parser = argparse.ArgumentParser(allow_abbrev=False, formatter_class=argparse.ArgumentDefaultsHelpFormatter, description="note: --arch is mandatory for running the script")
    common_args(parser)
    options = parser.parse_args()

    set_thread_environment(options.num_of_threads)
    
    # Load correct module
    module = load_module(
        "vector_test_module" if options.run_on_hvx else "scalar_test_module",
        VECTOR_TEST_SCRIPT if options.run_on_hvx else SCALAR_TEST_SCRIPT
    )
    
    # set the module according to the user args passed
    module.set_q6version(options.arch_version)
    module.set_linux_env(options.linux_env)

    # Clear failed_tests files at the start of each run
    failed_tests_dir = 'test_results'
    os.makedirs(failed_tests_dir, exist_ok=True)
    failed_tests_file = os.path.join(failed_tests_dir, 'failed_tests')
    failed_tests_hvx_file = os.path.join(failed_tests_dir, 'failed_tests_hvx')
    if os.path.exists(failed_tests_file):
        os.remove(failed_tests_file)
    if os.path.exists(failed_tests_hvx_file):
        os.remove(failed_tests_hvx_file)

    # Arch is mandatory
    if not options.arch_version:
        print("ARCH is mandatory. Please check your flags.")
        sys.exit(1)

    # case: arch provided , clean_build flag set -> clean the build
    if options.clean_build:
        module.clean_build()

    # case: arch provided, test passed-> Run the specific testcase / all testcases for that libs
    if options.test:
        # check if its a singletest or a library name:
        if module.check_libs(options.test): # confirms its a library
            # Build only this library's executables, not the full sweep.
            module.build_lib(options.test, sim_only=options.run_sim, dsp_only=not options.run_sim)
            run_lib_tests(module, options.test, options.run_benchmark, sim=options.run_sim)
        else: # confirms its a single test
            kernel_info = dict_kernels.get(options.test)
            if not kernel_info:
                print("Test name not found or Invalid")
                sys.exit(1)
            try:
                test_name = kernel_info["benchmark"] if options.run_benchmark else kernel_info["accuracy"]
            except KeyError as e:
                print(f"Invalid test name or missing key: {e}")
                sys.exit(1)
            except Exception as e:
                print(f"Unexpected error: {e}")
                sys.exit(1)

            if test_name is None or test_name.strip() == "":
                print("Testcase is not found")
                sys.exit(1)
            if options.run_on_hvx:
                parts = dict_kernels[options.test]['lib'].split('/',1)
                if not parts[0].endswith("_hvx"):
                    parts[0] = f"{parts[0]}_hvx"
                test_type = "/".join(parts)
            else:
                test_type = dict_kernels[options.test]['lib']

            # Build only this single test's .so, not the full sweep.
            module.build_single(test_type, test_name, sim_only=options.run_sim, dsp_only=not options.run_sim)
            run_single_test(module, test_name, test_type, benchmark=options.run_benchmark, sim=options.run_sim)

    # case: arch provided, brnchmark flag set -> Run only the benchmark tests on sim else run all test on target
    elif options.run_benchmark:
        module.build_sources()
        if options.run_sim:
            if module.run_benchmark_tests_on_simulator() !=0:
                sys.exit(1)
        else:
            if module.run_all(options.run_benchmark) != 0:
                sys.exit(1)

    # Case: arch provided , sim run flag set -> run accuracy testcases on simulator
    elif options.run_sim:
        module.build_sources()
        if module.run_accuracy_tests_on_simulator() != 0:
            sys.exit(1)
    # Case: arch provided, run all tests on target
    else:
        module.build_sources()
        if module.run_all(options.run_benchmark) != 0:
            sys.exit(1)
    
    print('Completed executing tests')
    sys.exit(0)
    
if __name__ == "__main__":
    main()
