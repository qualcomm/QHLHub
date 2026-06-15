import os
import subprocess
import sys

DSP_OUT = '/vendor/qhl_hvx'
sim_err_cnt_hvx=0

if 'HEXAGON_SDK_ROOT' not in os.environ:
    print('SDK environment not set up')
    exit(255)

HEXAGON_SDK_ROOT = os.environ.get('HEXAGON_SDK_ROOT')
TOOLS_VERSION = os.environ.get('DEFAULT_TOOLS_VARIANT')

QHL_ROOT_LOCATION = os.path.join(HEXAGON_SDK_ROOT, 'libs','qhl')
#VECTOR_TESTS_LOCATION = os.path.join(QHL_ROOT_LOCATION, 'vector', 'tests')
VECTOR_TESTS_LOCATION = os.path.join(QHL_ROOT_LOCATION, 'tests')

# Q6VERSION = 'v68'
DSP_DOMAIN = 3


# Hexagon Simulator
DEFAULT_HEXAGON_TOOLS_ROOT = os.environ.get('DEFAULT_HEXAGON_TOOLS_ROOT')
if os.name == 'nt':
    DEFAULT_HEXAGON_TOOLS_ROOT=DEFAULT_HEXAGON_TOOLS_ROOT.replace("/","\\")
    HEXAGON_SDK_ROOT=HEXAGON_SDK_ROOT.replace("/","\\")
HEXAGON_SIM = os.path.join(DEFAULT_HEXAGON_TOOLS_ROOT, "Tools", "bin", "hexagon-sim")

REPORTS_DIR = 'test_results'
os.makedirs(REPORTS_DIR, exist_ok=True)
REPORT_NAME_DSP = 'report-tests-dsp.txt'
REPORT_NAME_SIM = 'report-tests-simulator.txt'

REPORT_DSP = os.path.join(REPORTS_DIR, REPORT_NAME_DSP)
REPORT_SIM = os.path.join(REPORTS_DIR, REPORT_NAME_SIM)

#Start with a new report everytime
if os.path.exists(REPORT_DSP):
    os.remove(REPORT_DSP)
if os.path.exists(REPORT_SIM):
    os.remove(REPORT_SIM)


def set_q6version(version):
    global Q6VERSION
    global HEX_SIM_ARG
    global HEX_SIM_ARG_TIMING
    global UNSIGNED_PD
    Q6VERSION = version
    UNSIGNED_PD = 1 if Q6VERSION > 'v68' else 0
    if Q6VERSION == 'v81':
        HEX_SIM_ARG = f"-m{Q6VERSION}qa_1"
    elif Q6VERSION == 'v79':
        HEX_SIM_ARG = f"-m{Q6VERSION}na_1 --quiet"
    elif Q6VERSION == 'v75':
        HEX_SIM_ARG = f"-m{Q6VERSION}na_1 --quiet"
    elif Q6VERSION == 'v73':
        HEX_SIM_ARG = f"-m{Q6VERSION}na_1 --quiet"
    elif Q6VERSION == 'v69':
        HEX_SIM_ARG = f"-m{Q6VERSION}na --quiet"
    elif Q6VERSION == 'v68':
        HEX_SIM_ARG = f"-m{Q6VERSION}n_1024 --quiet"
    else:
        HEX_SIM_ARG = f"-m{Q6VERSION}a_1024 --quiet"

    if Q6VERSION == 'v81':
        HEX_SIM_ARG_TIMING = f"-m{Q6VERSION}qa_1 --timing --quiet"
    elif Q6VERSION == 'v79':
        HEX_SIM_ARG_TIMING = f"-m{Q6VERSION}na_1 --timing --quiet"
    elif Q6VERSION == 'v75':
        HEX_SIM_ARG_TIMING = f"-m{Q6VERSION}na_1 --timing --quiet"
    elif Q6VERSION == 'v73':
        HEX_SIM_ARG_TIMING = f"-m{Q6VERSION}na_1 --timing --quiet"
    elif Q6VERSION == 'v69':
        HEX_SIM_ARG_TIMING = f"-m{Q6VERSION}na --timing --quiet"
    elif Q6VERSION == 'v68':
        HEX_SIM_ARG_TIMING = f"-m{Q6VERSION}n_1024 --timing --quiet"
    else:
        HEX_SIM_ARG_TIMING = f"-m{Q6VERSION}a_1024 --timing --quiet"
    global BINARY_DIR 
    BINARY_DIR= f"hexagon_ReleaseG_{TOOLS_VERSION}_{Q6VERSION}"
    global VECTOR_BINARY_DIR 
    VECTOR_BINARY_DIR= os.path.join(QHL_ROOT_LOCATION, 'vector' , BINARY_DIR)

    global RUNELF_BIN 
    RUNELF_BIN = os.path.join( HEXAGON_SDK_ROOT, "rtos", "qurt", f"compute{Q6VERSION}", "sdksim_bin", "runelf.pbn" )


def check_return_value(return_value, cmd):
    if return_value == 0:
        return 0
    else:
        print(f"Error executing {cmd}")
        return 1

def clean_tests(lib):
    print(f"Clean destination folder on the target for: {lib}" )
    with open(REPORT_DSP, "a") as f:
        f.write(f"Clean destination folder on the target for: {lib}\n")

    cmd = f"adb shell rm -rf /vendor/qhl/{lib}/"
    return_value = os.system(cmd)
    error = check_return_value(return_value, cmd)
    return error



def push_test_data(lib):
    # test_data lives under tests/qhdsp/<subdir>/test_data (no _hvx suffix)
    lib_parts = lib.split('/')
    lib_parts[0] = lib_parts[0].replace('_hvx', '')
    src_lib = '/'.join(lib_parts)
    cmd = f"adb push {VECTOR_TESTS_LOCATION}/{src_lib}/test_data {DSP_OUT}/{lib}/"
    return_value = os.system(cmd)
    error = check_return_value(return_value, cmd)
    if (error != 0):
        return error

    return 0

#Push binaries from run_main_on_hexagon library to /vendor/bin/
def push_run_main_on_hexagon_binaries():
    cmd = f'adb push {HEXAGON_SDK_ROOT}/libs/run_main_on_hexagon/ship/hexagon_{TOOLS_VERSION}_{Q6VERSION}/librun_main_on_hexagon_skel.so /vendor/bin'
    return_value = os.system(cmd)
    error = check_return_value(return_value, cmd)
    if (error != 0):
        return error

    cmd = f'adb push {HEXAGON_SDK_ROOT}/libs/run_main_on_hexagon/ship/hexagon_{TOOLS_VERSION}_{Q6VERSION}/test_main.so /vendor/bin'
    return_value = os.system(cmd)
    error = check_return_value(return_value, cmd)
    if (error != 0):
        return error


    cmd = f'adb push {HEXAGON_SDK_ROOT}/libs/run_main_on_hexagon/ship/android_aarch64/run_main_on_hexagon /vendor/bin/'
    return_value = os.system(cmd)
    error = check_return_value(return_value, cmd)
    if (error != 0):
        return error

    return 0

def clean_build():
    try:
        process = subprocess.run(['make', 'RUN_ON_HVX=1','clean', f'V={Q6VERSION}'], check=True, cwd=VECTOR_TESTS_LOCATION)
    except subprocess.CalledProcessError as e:
        print(f"Error: {e}")
        sys.exit(1)

def build_sources():
    try:
        process = subprocess.run(['make', 'RUN_ON_HVX=1',f'V={Q6VERSION}'],check=True, cwd=VECTOR_TESTS_LOCATION)
    except subprocess.CalledProcessError as e:
        print(f"Error: {e}")
        sys.exit(1)

def check_libs(lib):
    LIBS = ['qhmath_hvx', 'qhblas_hvx', 'qhdsp_hvx/lms', 'qhdsp_hvx/filters', 'qhdsp_hvx/image_processing', 'qhdsp_hvx/fft']
    return lib in LIBS


def run_all(is_benchmark=None):

    #Run the tests corresponding to below libraries
    LIBS = ['qhmath_hvx', 'qhblas_hvx', 'qhdsp_hvx/lms', 'qhdsp_hvx/filters', 'qhdsp_hvx/image_processing', 'qhdsp_hvx/fft']
    run_sub_lib(LIBS, is_benchmark)
    return 0

def ensure_list(x): 
    if isinstance(x, str): 
        return [x] 
    return x

def run_sub_lib(sub_lib, is_benchmark=None, sim_test=None):
    NOT_TO_RUN_ON_SIMULATOR = ['test_cholesky_decomposition_af_qhl', 'test_cholesky_decomposition_ah_qhl', 'test_cholesky_decomposition_ahf_qhl', 'test_cholesky_decomposition_aqf32_qhl', 'test_cholesky_decomposition_aw_qhl', 
                               'test_matrix_matrix_mpy_ab_qhl', 'test_matrix_matrix_mpy_af_qhl', 'test_matrix_matrix_mpy_ah_qhl', 'test_matrix_matrix_mpy_ahf_qhl', 'test_matrix_matrix_mpy_aqf32_qhl', 'test_matrix_matrix_mpy_aw_qhl', 
                               'test_ah_matrix_matrix_mpy_ab_qhl', 'test_aw_matrix_matrix_mpy_ah_qhl', 'test_ah_matrix_integrate_ab_qhl', 'test_ah_matrix_vector_mpy_ab_qhl', 'test_aw_matrix_integrate_ah_qhl', 'test_aw_matrix_vector_mpy_ah_qhl', 
                               'test_matrix_integrate_af_qhl', 'test_matrix_integrate_ahf_qhl', 'test_matrix_integrate_aw_qhl', 'test_matrix_sym_rank_k_update_af_qhl', 'test_matrix_sym_rank_k_update_aqf32_qhl', 'test_matrix_transpose_aqf32_qhl',
                               'test_matrix_vector_mpy_ab_qhl', 'test_matrix_vector_mpy_af_qhl', 'test_matrix_vector_mpy_ah_qhl', 'test_matrix_vector_mpy_ahf_qhl', 'test_matrix_vector_mpy_aqf32_qhl', 'test_matrix_vector_mpy_aw_qhl', 'test_log10_ahf_qhl', 'test_2d_fft_real_ah_qhl', 'test_2d_fft_real_ahf_qhl'] 
    prefix= 'bench' if is_benchmark else 'test'
    target_type= 'sim' if sim_test else 'dsp'
    for lib in ensure_list(sub_lib):
        lib_parts = lib.split('/')
        if not lib_parts[0].endswith("_hvx"): lib_parts[0] = lib_parts[0] + "_hvx"
        dir_path = os.path.join(VECTOR_TESTS_LOCATION, "output", target_type, *lib_parts)
        if not os.path.isdir(dir_path):
            print(f"The {lib} library doesnt exist")
            return 1  # error if folder doesn't exist
        for filename in os.listdir(dir_path):
            if filename.startswith(prefix):
                if target_type == 'dsp':
                    run_single_test(filename, lib, is_benchmark)
                else:
                    filename_to_search = filename.replace('.so','')
                    if filename_to_search not in NOT_TO_RUN_ON_SIMULATOR:
                        if os.name == 'nt':
                            lib = lib.replace("/","\\")
                        run_single_test_on_simulator(filename, lib, is_benchmark)
    if sim_err_cnt_hvx > 0:
        print(f"\n{sim_err_cnt_hvx} error(s) found.")
        # Print the contents of the failed tests file
        failed_tests_file = os.path.join('test_results', 'failed_tests_hvx')
        if os.path.exists(failed_tests_file):
            print("\nFailed tests:")
            print("-" * 50)
            with open(failed_tests_file, 'r') as f:
                for line in f:
                    # Extract the test name from each line
                    test_name = line.split()[0] if line.strip() else ""
                    if test_name:
                        print(test_name)
            print("-" * 50)
    else:
        print(f"\nAll tests passed successfully!")
    return 0



def run_single_test(test_name, test_type, is_benchmark):
    if not test_name.endswith(".so"):
        test_name += ".so" 
    print(f"WAIT for device on ADB")
    with open(REPORT_DSP, "a") as f:
        f.write(f"WAIT for device on ADB\n")
    cmd = f"adb wait-for-device"
    return_value = os.system(cmd)
    error = check_return_value(return_value, cmd)
    if error != 0:
        return error

    if push_run_main_on_hexagon_binaries() != 0:
        return 1

    print(f"Running test {test_name} on target")
    with open(REPORT_DSP, "a") as f:
       f.write(f"Running {'benchmark' if is_benchmark else 'accuracy'} test {test_name} on target\n")

    lib_name = test_name
    if clean_tests(test_type) != 0:
        return 1

    #Same as in push_tests(), but we are pushing only one library file
    cmd = f"adb shell mkdir -p /vendor/qhl_hvx/{test_type}"
    return_value = os.system(cmd)
    error = check_return_value(return_value, cmd)
    if error != 0:
        return error
    
    cmd = f"adb shell cp -v //vendor/bin/*run_main_on_hexagon* /vendor/qhl_hvx/{test_type}/"
    return_value = os.system(cmd)
    error = check_return_value(return_value, cmd)
    if error != 0:
        return error

    cmd = f"adb shell chmod 777 /vendor/qhl_hvx/{test_type}/run_main_on_hexagon"
    return_value = os.system(cmd)
    error = check_return_value(return_value, cmd)
    if error != 0:
        return error

    cmd = f"adb push {VECTOR_TESTS_LOCATION}/output/dsp/{test_type}/{lib_name} /vendor/qhl_hvx/{test_type}"
    return_value = os.system(cmd)
    error = check_return_value(return_value, cmd)
    if error != 0:
        return error

    #Enable routing of runtime FARF messages to logcat
    command_string = "echo 0x1f > /vendor/lib/rfsa/dsp/sdk/run_main_on_hexagon.farf"
    try:
        process = subprocess.run(['adb', 'shell', command_string], check=True)
    except subprocess.CalledProcessError as e:
        print(f"Error: {e}")
        return 1

    if test_type == 'qhdsp_hvx/fft':
        if push_test_data(test_type) != 0:
            return 1
    
    if test_type == 'qhdsp_hvx/image_processing':
        if push_test_data(test_type) != 0:
            return 1
    command_string = f'export DSP_LIBRARY_PATH=/vendor/lib/rfsa/dsp/sdk && cd {DSP_OUT}/{test_type} && ./run_main_on_hexagon {DSP_DOMAIN} {DSP_OUT}/{test_type}/{lib_name} unsigned_pd={UNSIGNED_PD}'
    #command_string = f'cd {DSP_OUT}/{test_type} && ./run_main_on_hexagon {DSP_DOMAIN} {DSP_OUT}/{test_type}/{lib_name} unsigned_pd={UNSIGNED_PD}'

    try:
        result = subprocess.run(['adb', 'shell', command_string], capture_output=True, check=True, text=True)
        output = result.stdout
        print(output, end='')
        with open(REPORT_DSP, "a") as f:
            f.write(output)
    except subprocess.CalledProcessError as e:
        print(f"Error: {e}")
        return 1

    return 0


def run_accuracy_tests_on_simulator():
    LIBS = ['qhmath_hvx', 'qhblas_hvx', 'qhdsp_hvx/filters', 'qhdsp_hvx/image_processing'] #qhdsp_hvx/lms kernels are excluded as they take too much time on simulator. Suggested to run those individually.
    run_sub_lib(LIBS, sim_test=True)
    return 0
    


def run_benchmark_tests_on_simulator():
    LIBS = ['qhmath_hvx', 'qhblas_hvx', 'qhdsp_hvx/lms', 'qhdsp_hvx/filters', 'qhdsp_hvx/image_processing']
    run_sub_lib(LIBS, is_benchmark=True, sim_test=True)
    return 0


def run_single_test_on_simulator(test_name, test_type, is_benchmark=None):
    global sim_err_cnt_hvx
    # user passes bench then use sim_arg_timing
    if(is_benchmark):
        flag = HEX_SIM_ARG_TIMING
    else:
        flag = HEX_SIM_ARG
    
    if not test_name.endswith(".so"):
        test_name += ".so"  
    RUN_MAIN_HEXAGON = ( f"{HEXAGON_SDK_ROOT}/libs/run_main_on_hexagon/ship/" f"hexagon_{TOOLS_VERSION}_{Q6VERSION}/run_main_on_hexagon_sim" )
    dir_path = os.path.join(VECTOR_TESTS_LOCATION, 'output', 'sim', test_type)
    test_path = os.path.join(dir_path, test_name)
    #print(f"Running {test_name} on simulator:")
    with open(REPORT_SIM, "a") as f:
        f.write(f"Running {'benchmark' if is_benchmark else 'accuracy'} test for {test_name} on simulator:\n")

    HEXAGON_EXEC_CMD_OPTIONS=''
    cmd = f"{HEXAGON_SIM} {flag} --simulated_returnval --usefs {VECTOR_BINARY_DIR} --cosim_file {VECTOR_BINARY_DIR}/q6ss.cfg --l2tcm_base 0xd800 --subsystem_base 0xFC90 --rtos {VECTOR_BINARY_DIR}/osam.cfg {RUNELF_BIN} -- {RUN_MAIN_HEXAGON} -- {test_path} {HEXAGON_EXEC_CMD_OPTIONS}" # | tee -a {REPORT_SIM}"
    #print(cmd)
    result = subprocess.run(cmd, shell=True, stdout=subprocess.PIPE, stderr=subprocess.PIPE, text=True)

	# Write to report file
    #print(f"VECTOR: -----------")
    with open(REPORT_SIM, 'a') as f:
        f.write(result.stdout)
  
    if (result.returncode != 0):
        print(f" ----- {test_name} ----- FAILED")
        sim_err_cnt_hvx += 1
        # Log failed test to file
        failed_tests_file = os.path.join('test_results', 'failed_tests_hvx')
        with open(failed_tests_file, 'a') as f:
            f.write(f"{test_name} failed at {dir_path}\n")
        return result.returncode
    else:
        print(f" ----- {test_name}  ----- PASSED")
    return 0

