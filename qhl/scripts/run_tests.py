import os
import argparse
import sys
import importlib.util
from dictionary_kernels import dict_kernels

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
    parser.add_argument("--arch", required=True, dest='arch_version', choices=["v68","v69","v73","v75","v79","v81"], help='Specify arch Versions of DSP')
    parser.add_argument("--sim", action='store_true', dest='run_sim', help='Run the tests on the simulator')
    parser.add_argument("--clean", action='store_true', dest='clean_build', help='Clean the build')
    parser.add_argument("--benchmark", dest="run_benchmark", action='store_true', help= "Run only the benchmark tests")
    parser.add_argument("--test", type=str, dest= "test", help="Run either a library or a single test")
    parser.add_argument("--domain", type=int, default=3, dest = "domain", help="Specify the domain on which test needs to be run")
    parser.add_argument("--unsigned-pd", type=int, choices=[0,1], dest = "unsigned_pd", help = "specify to run test on unsigned PD")
    parser.add_argument("--hvx", dest='run_on_hvx', action='store_true', help="Build and run only the HVX testcases")
    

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


def main():
    parser = argparse.ArgumentParser(allow_abbrev=False, formatter_class=argparse.ArgumentDefaultsHelpFormatter, description="note: --arch is mandatory for running the script")
    common_args(parser)
    global options
    options = parser.parse_args()
    
    
    # Load correct module
    module = load_module(
        "vector_test_module" if options.run_on_hvx else "scalar_test_module",
        VECTOR_TEST_SCRIPT if options.run_on_hvx else SCALAR_TEST_SCRIPT
    )
    
    # set the module according to the user args passed
    module.set_q6version(options.arch_version)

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

    # Always build sources after optional clean
    module.build_sources()

    # case: arch provided, test passed-> Run the specific testcase / all testcases for that libs
    if options.test:
        # check if its a singletest or a library name:
        if module.check_libs(options.test): # confirms its a library
            #benchmark_test
            if options.run_benchmark:
                run_lib_tests(module, options.test, benchmark=True, sim=options.run_sim)
            else:
                run_lib_tests(module, options.test, benchmark=False, sim=options.run_sim)
        else: # confirms its a single test
            kernel_info = dict_kernels.get(options.test)
            if not kernel_info:
                print("Test name not found or Invalid")
                sys.exit(1)
            try:
                test_name = kernel_info["benchmark"] if options.run_benchmark else kernel_info["accuracy"]
                #if options.run_on_hvx:
                 #   test_name = kernel_info["benchmark"] if options.run_benchmark else kernel_info["vector"]["accuracy"]
                #else:
                #    test_name = kernel_info["scalar"]["benchmark"] if options.run_benchmark else kernel_info["scalar"]["accuracy"]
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
            
            run_single_test(module, test_name, test_type, benchmark=options.run_benchmark, sim=options.run_sim)

    # case: arch provided, brnchmark flag set -> Run only the benchmark tests on sim else run all test on target
    elif options.run_benchmark:
        if options.run_sim:
            if module.run_benchmark_tests_on_simulator() !=0:
                sys.exit(1)
        else:
            if module.run_all(options.run_benchmark) != 0:
                sys.exit(1)

    # Case: arch provided , sim run flag set -> run accuracy testcases on simulator 
    elif options.run_sim:
        if module.run_accuracy_tests_on_simulator() != 0:
            sys.exit(1)
    # Case: arch provided, run all tests on target
    else:
        if module.run_all(options.run_benchmark) != 0:
            sys.exit(1)
    
    print('Completed executing tests')
    sys.exit(0)
    
if __name__ == "__main__":
    main()
