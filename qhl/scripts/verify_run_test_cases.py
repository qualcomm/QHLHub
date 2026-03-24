#!/usr/bin/env python3
"""
Script to validate and run test cases from dictionary_kernels.py.
"""

import os
import sys
import argparse
import re
from pathlib import Path

# Valid directory patterns (for paths from modified.txt)
VALID_PATH_PATTERNS = [
    "scalar/tests/qhblas",
    "scalar/tests/qhcomplex", 
    "scalar/tests/qhdsp",
    "scalar/tests/qhmath",
    "vector/tests/qhmath_hvx",
    "vector/tests/qhblas_hvx",
    "vector/tests/qhdsp_hvx"
]

# Library mapping based on directory pattern
LIB_MAPPING = {
    "scalar/tests/qhblas": "qhblas",
    "scalar/tests/qhcomplex": "qhcomplex",
    "scalar/tests/qhdsp": "qhdsp",
    "scalar/tests/qhmath": "qhmath",
    "vector/tests/qhmath_hvx": "qhmath_hvx",
    "vector/tests/qhblas_hvx": "qhblas_hvx",
    "vector/tests/qhdsp_hvx": "qhdsp_hvx"
}

def parse_modified_file(modified_file_path):
    """
    Parse the modified.txt file and extract test files and dictionary file.
    
    Args:
        modified_file_path (str): Path to the modified.txt file
        
    Returns:
        tuple: (test_files list, dict_modified boolean)
    """
    test_files = []
    dict_modified = False
    
    if not os.path.exists(modified_file_path):
        print(f"Error: {modified_file_path} not found!")
        return test_files, dict_modified
    
    with open(modified_file_path, 'r') as f:
        for line in f:
            line = line.strip()
            if not line:
                continue
                
            # Normalize path separators
            normalized_path = line.replace('\\', '/')
            
            # Check if dictionary_kernels.py is modified
            if 'dictionary_kernels.py' in normalized_path:
                dict_modified = True
                print(f"  Found dictionary_kernels.py in modified files")
                continue
            
            # Check if it's a test file (starts with test_ or bench_)
            file_name = os.path.basename(normalized_path)
            if (file_name.startswith('test_') or file_name.startswith('bench_')) and \
               (file_name.endswith('.c') or file_name.endswith('.cpp')):
                # Convert to relative path from scripts folder
                if normalized_path.startswith('qhl/'):
                    # Remove 'qhl/' prefix and add '../' to make it relative to scripts folder
                    relative_path = '../' + normalized_path[4:]
                    test_files.append(relative_path)
                else:
                    # If path doesn't start with 'qhl/', try to use it as is
                    test_files.append(normalized_path)
    
    return test_files, dict_modified

def validate_file_path(file_path):
    """
    Validate if the file path is in one of the allowed directories.
    
    Args:
        file_path (str): Path to the file
        
    Returns:
        tuple: (is_valid, directory_type, lib_name)
    """
    # Normalize path separators
    normalized_path = file_path.replace('\\', '/')
    
    # Check against valid path patterns
    for pattern in VALID_PATH_PATTERNS:
        # For paths from modified.txt, check if the pattern is contained in the path
        if pattern in normalized_path:
            # Find the matching directory type for relative path construction
            if normalized_path.startswith('../'):
                directory_type = '../' + pattern
            else:
                directory_type = pattern
            return True, directory_type, LIB_MAPPING[pattern]
    
    return False, None, None

def validate_file_name(file_name):
    """
    Validate if the file name starts with 'bench_' or 'test_'.
    
    Args:
        file_name (str): Name of the file
        
    Returns:
        tuple: (is_valid, test_type, function_name)
    """
    if file_name.startswith('bench_'):
        # Remove 'bench_' prefix and file extension
        function_name = re.sub(r'^bench_', '', file_name)
        function_name = re.sub(r'\.(c|cpp)$', '', function_name)
        return True, 'benchmark', function_name
    elif file_name.startswith('test_'):
        # Remove 'test_' prefix and file extension  
        function_name = re.sub(r'^test_', '', file_name)
        function_name = re.sub(r'\.(c|cpp)$', '', function_name)
        return True, 'accuracy', function_name
    
    return False, None, None

def generate_expected_test_case(function_name, lib_name, directory_type, test_type):
    """
    Generate expected test case entry for validation.
    
    Args:
        function_name (str): Function name extracted from file
        lib_name (str): Library name based on directory
        directory_type (str): Directory path type
        test_type (str): 'accuracy' or 'benchmark'
        
    Returns:
        tuple: (qhl_key, expected_test_name, is_vector)
    """
    # Create the qhl_ prefixed key
    qhl_key = f'qhl_{function_name}'
    
    # Determine if it's scalar or vector based on directory
    is_vector = 'vector/' in directory_type
    
    # Generate expected test name
    if test_type == 'accuracy':
        expected_test_name = f'test_{function_name}_qhl'
    else:  # benchmark
        expected_test_name = f'bench_{function_name}_qhl'
    
    return qhl_key, expected_test_name, is_vector, lib_name

def read_dictionary_kernels():
    """
    Read the current dictionary_kernels.py file.
    
    Returns:
        str: Content of the file
    """
    dict_file_path = 'dictionary_kernels.py'
    
    if not os.path.exists(dict_file_path):
        print(f"Error: {dict_file_path} not found!")
        sys.exit(1)
    
    with open(dict_file_path, 'r') as f:
        return f.read()

def validate_test_case_in_dictionary(content, qhl_key, expected_test_name, is_vector, lib_name, test_type):
    """
    Validate if a test case exists in the dictionary with correct format.
    
    Args:
        content (str): Dictionary file content
        qhl_key (str): Test case key (e.g., 'qhl_abc_f')
        expected_test_name (str): Expected test name (e.g., 'test_abc_f_qhl')
        is_vector (bool): Whether this is a vector test
        lib_name (str): Expected library name
        test_type (str): 'accuracy' or 'benchmark'
        
    Returns:
        tuple: (exists, is_correct_format, error_message)
    """
    # Check if the key exists
    key_pattern = f"'{qhl_key}':"
    if key_pattern not in content:
        return False, False, f"Test case key '{qhl_key}' not found in dictionary"
    
    # Extract the test case entry
    try:
        # Find the entry for this key
        key_index = content.find(key_pattern)
        # Find the closing braces for this entry
        brace_count = 0
        entry_start = key_index
        entry_end = key_index
        
        for i in range(key_index, len(content)):
            if content[i] == '{':
                brace_count += 1
            elif content[i] == '}':
                brace_count -= 1
                if brace_count == 0:
                    entry_end = i + 1
                    break
        
        entry = content[entry_start:entry_end]
        
        # Validate library
        if f"'lib': '{lib_name}'" not in entry:
            return True, False, f"Incorrect library. Expected '{lib_name}'"
        
        # Validate test name in correct domain
        domain = 'vector' if is_vector else 'scalar'
        test_field = 'accuracy' if test_type == 'accuracy' else 'benchmark'
        
        # Check if the test name is in the correct domain and field
        expected_pattern = f"'{domain}': {{.*'{test_field}': '{expected_test_name}'"
        if not re.search(expected_pattern, entry, re.DOTALL):
            return True, False, f"Test name '{expected_test_name}' not found in '{domain}':'{test_field}' field"
        
        # Check that the opposite domain has None for this test type
        opposite_domain = 'scalar' if is_vector else 'vector'
        opposite_pattern = f"'{opposite_domain}': {{.*'{test_field}': None"
        if not re.search(opposite_pattern, entry, re.DOTALL):
            return True, False, f"Expected None in '{opposite_domain}':'{test_field}' field"
        
        return True, True, None
        
    except Exception as e:
        return True, False, f"Error parsing entry: {str(e)}"

def run_test_case(qhl_key, args, is_hvx=False):
    """
    Run the test case using run_tests.py.
    
    Args:
        qhl_key (str): Test case key to run
        args: Parsed arguments from argparse
        is_hvx (bool): Whether this is an HVX (vector) test case
    """
    print(f"\nRunning test case: {qhl_key}")
    
    # Build the command using run_tests.py (same directory)
    cmd_parts = ['python', 'run_tests.py']
    
    # Add all the arguments that were passed to our script
    cmd_parts.extend(['--arch', args.arch_version])
    cmd_parts.extend(['--test-name', qhl_key])
    
    if args.run_sim:
        cmd_parts.append('--sim')
    
    if args.clean_build:
        cmd_parts.append('--clean')
        
    if args.run_benchmark:
        cmd_parts.append('--benchmark')
        
    if args.lib_name:
        cmd_parts.extend(['--lib', args.lib_name])
        
    if args.domain != 3:  # Only add if not default
        cmd_parts.extend(['--domain', str(args.domain)])
        
    if args.unsigned_pd is not None:
        cmd_parts.extend(['--unsigned-pd', str(args.unsigned_pd)])
        
    # Automatically add --hvx for vector test cases, or if user explicitly passed it
    if is_hvx or args.run_hvx:
        cmd_parts.append('--hvx')
    
    cmd = ' '.join(cmd_parts)
    print(f"Executing: {cmd}")
    
    # Execute the command
    result = os.system(cmd)
    
    if result == 0:
        print(f" Test case {qhl_key} executed successfully!")
    else:
        print(f" Test case {qhl_key} failed with exit code {result}")
        return False
    
    return True

# arguments parser - same as run_tests.py
def common_args(parser):
    parser.add_argument("--arch", required=True, dest='arch_version', choices=["v68","v69","v73","v75","v79","v81","v85"], help='Specify arch Versions of DSP')
    parser.add_argument("--sim", action='store_true', dest='run_sim', help='Run the tests on the simulator')
    parser.add_argument("--clean", action='store_true', dest='clean_build', help='Clean the build')
    parser.add_argument("--benchmark", dest="run_benchmark", action='store_true', help= "Run only the benchmark tests")
    parser.add_argument("--lib", type=str, dest="lib_name", help="Run all the testcases for these lib")
    parser.add_argument("--test-name", type=str, dest= "test_name", help="Run the testcases specified")
    parser.add_argument("--domain", type=int, default=3, dest = "domain", help="Specify the domain on which test needs to be run")
    parser.add_argument("--unsigned-pd", type=int, choices=[0,1], dest = "unsigned_pd", help = "specify to run test on unsigned PD")
    parser.add_argument("--hvx", dest='run_hvx', action='store_true', help="Build and run only the HVX testcases")
    parser.add_argument("--no-run", action='store_true', dest='no_run', help='Only validate dictionary, do not run tests')

def main():
    parser = argparse.ArgumentParser(
        allow_abbrev=False, 
        formatter_class=argparse.ArgumentDefaultsHelpFormatter, 
        description="Validate test cases in dictionary_kernels.py and run them. Note: --arch is mandatory for running the script"
    )
    
    parser.add_argument(
        'modified_file', 
        help='Path to modified.txt file containing list of changed files'
    )
    
    common_args(parser)
    
    args = parser.parse_args()
    
    print("QHL Test Case Validation & Execution Script")
    print("=" * 50)
    
    # Parse modified.txt file to get test files and check if dictionary is modified
    print(f"\nParsing modified file: {args.modified_file}")
    test_files, dict_modified = parse_modified_file(args.modified_file)
    
    if not test_files:
        print("No test files found in modified.txt!")
        sys.exit(1)
    
    print(f"Found {len(test_files)} test files in modified.txt")
    
    # Check if dictionary_kernels.py is modified
    if not dict_modified:
        print("\n" + "!" * 50)
        print("WARNING: dictionary_kernels.py is NOT in the modified files list!")
        print("New test cases must be added to dictionary_kernels.py")
        print("!" * 50)
        sys.exit(1)
    
    print(" dictionary_kernels.py is in the modified files list")
    
    # Validate all test files
    valid_files = []
    
    for file_path in test_files:
        print(f"\nValidating: {file_path}")
        
        # Check if file exists
        if not os.path.exists(file_path):
            print(f" File does not exist: {file_path}")
            continue
        
        # Validate directory path
        is_valid_path, directory_type, lib_name = validate_file_path(file_path)
        if not is_valid_path:
            print(f" Invalid directory path: {file_path}")
            print(f"    Must be in one of: {', '.join(VALID_PATH_PATTERNS)}")
            continue
        
        # Validate file name
        file_name = os.path.basename(file_path)
        is_valid_name, test_type, function_name = validate_file_name(file_name)
        if not is_valid_name:
            print(f" Invalid file name: {file_name}")
            print(" Must start with 'bench_' or 'test_'")
            continue
        
        print(f"    Valid file")
        print(f"    Directory: {directory_type}")
        print(f"    Library: {lib_name}")
        print(f"    Test type: {test_type}")
        print(f"    Function: {function_name}")
        
        valid_files.append({
            'path': file_path,
            'directory_type': directory_type,
            'lib_name': lib_name,
            'test_type': test_type,
            'function_name': function_name
        })
    
    if not valid_files:
        print("\n No valid files found!")
        sys.exit(1)
    
    print(f"\n  Found {len(valid_files)} valid test files")
    
    # Read dictionary_kernels.py
    print("\nReading dictionary_kernels.py...")
    dict_content = read_dictionary_kernels()
    print("  Dictionary loaded successfully")
    
    # Validate each test case in dictionary
    print("\n" + "=" * 50)
    print("VALIDATING TEST CASES IN DICTIONARY")
    print("=" * 50)
    
    validation_errors = []
    test_cases_to_run = []
    
    for file_info in valid_files:
        qhl_key, expected_test_name, is_vector, lib_name = generate_expected_test_case(
            file_info['function_name'],
            file_info['lib_name'],
            file_info['directory_type'],
            file_info['test_type']
        )
        
        print(f"\nValidating: {qhl_key}")
        print(f"  Expected test name: {expected_test_name}")
        print(f"  Domain: {'vector' if is_vector else 'scalar'}")
        print(f"  Library: {lib_name}")
        print(f"  Type: {file_info['test_type']}")
        
        exists, is_correct, error_msg = validate_test_case_in_dictionary(
            dict_content, 
            qhl_key, 
            expected_test_name, 
            is_vector, 
            lib_name,
            file_info['test_type']
        )
        
        if not exists:
            print(f" {error_msg}")
            validation_errors.append(f"{qhl_key}: {error_msg}")
        elif not is_correct:
            print(f" {error_msg}")
            validation_errors.append(f"{qhl_key}: {error_msg}")
        else:
            print(f" Test case correctly added to dictionary")
            test_cases_to_run.append({
                'key': qhl_key,
                'is_hvx': is_vector
            })
    
    # Report validation results
    print("\n" + "=" * 50)
    print("VALIDATION SUMMARY")
    print("=" * 50)
    
    if validation_errors:
        print(f"\n Found {len(validation_errors)} validation error(s):\n")
        for error in validation_errors:
            print(f"  • {error}")
        print("\nPlease fix the dictionary_kernels.py entries and try again.")
        sys.exit(1)
    else:
        print(f"\n All {len(test_cases_to_run)} test cases are correctly added to dictionary!")
    
    # Run test cases if requested
    if not args.no_run and test_cases_to_run:
        print("\n" + "=" * 50)
        print("RUNNING TEST CASES")
        print("=" * 50)
        
        failed_tests = []
        
        for case_info in test_cases_to_run:
            success = run_test_case(case_info['key'], args, case_info['is_hvx'])
            if not success:
                failed_tests.append(case_info['key'])
        
        # Final summary
        print("\n" + "=" * 50)
        print("EXECUTION SUMMARY")
        print("=" * 50)
        
        if failed_tests:
            print(f"\n {len(failed_tests)} test(s) failed:")
            for test in failed_tests:
                print(f"  • {test}")
            sys.exit(1)
        else:
            print(f"\n All {len(test_cases_to_run)} test cases executed successfully!")
    
    print("\n" + "=" * 50)
    print("Script completed successfully!")
    print("=" * 50)

if __name__ == '__main__':
    main()
