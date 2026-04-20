#!/usr/bin/env python3
"""
Script to validate test cases from dictionary_kernels.py and generate configuration.

Usage:
    python verify_test_cases.py <modified_file>

Example:
    python verify_test_cases.py modified_files.txt
    python verify_test_cases.py modified_files.txt

The modified_file should contain a list of changed files (one per line).
This script will:
1. Parse the modified file to find test case files
2. Validate that corresponding entries exist in dictionary_kernels.py
3. Output JSON configuration showing scalar/vector test cases and their libraries
"""

import os
import sys
import argparse
import re
import json
from pathlib import Path

# Valid directory patterns (for paths from modified_files.txt)
# Including subdirectories for qhdsp and qhdsp_hvx
VALID_PATH_PATTERNS = [
    "scalar/tests/qhblas",
    "scalar/tests/qhcomplex",
    "scalar/tests/qhdsp/common",
    "scalar/tests/qhdsp/decimation",
    "scalar/tests/qhdsp/error_correction",
    "scalar/tests/qhdsp/fft",
    "scalar/tests/qhdsp/filters",
    "scalar/tests/qhdsp/internal",
    "scalar/tests/qhdsp/interpolation",
    "scalar/tests/qhdsp",  # Keep base path for backward compatibility
    "scalar/tests/qhmath",
    "vector/tests/qhmath_hvx",
    "vector/tests/qhblas_hvx",
    "vector/tests/qhdsp_hvx/fft",
    "vector/tests/qhdsp_hvx/filters",
    "vector/tests/qhdsp_hvx/image_processing",
    "vector/tests/qhdsp_hvx/lms",
    "vector/tests/qhdsp_hvx/sparse_convolution",
    "vector/tests/qhdsp_hvx"  # Keep base path for backward compatibility
]

# Library mapping based on directory pattern
# Maps test directory paths to their corresponding library names (with subdirectories)
LIB_MAPPING = {
    "scalar/tests/qhblas": "qhblas",
    "scalar/tests/qhcomplex": "qhcomplex",
    "scalar/tests/qhdsp/common": "qhdsp/common",
    "scalar/tests/qhdsp/decimation": "qhdsp/decimation",
    "scalar/tests/qhdsp/error_correction": "qhdsp/error_correction",
    "scalar/tests/qhdsp/fft": "qhdsp/fft",
    "scalar/tests/qhdsp/filters": "qhdsp/filters",
    "scalar/tests/qhdsp/internal": "qhdsp/internal",
    "scalar/tests/qhdsp/interpolation": "qhdsp/interpolation",
    "scalar/tests/qhdsp": "qhdsp",
    "scalar/tests/qhmath": "qhmath",
    "vector/tests/qhmath_hvx": "qhmath_hvx",
    "vector/tests/qhblas_hvx": "qhblas_hvx",
    "vector/tests/qhdsp_hvx/fft": "qhdsp_hvx/fft",
    "vector/tests/qhdsp_hvx/filters": "qhdsp_hvx/filters",
    "vector/tests/qhdsp_hvx/image_processing": "qhdsp_hvx/image_processing",
    "vector/tests/qhdsp_hvx/lms": "qhdsp_hvx/lms",
    "vector/tests/qhdsp_hvx/sparse_convolution": "qhdsp_hvx/sparse_convolution",
    "vector/tests/qhdsp_hvx": "qhdsp_hvx"
}

def parse_modified_file(modified_file_path):
    """
    Parse the modified_files.txt file and extract test files and dictionary file.

    Args:
        modified_file_path (str): Path to the modified_files.txt file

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
        # For paths from modified_files.txt, check if the pattern is contained in the path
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

        # Extract the library from the entry
        lib_match = re.search(r"'lib':\s*'([^']+)'", entry)
        if not lib_match:
            return True, False, "Could not find 'lib' field in entry"
        
        actual_lib = lib_match.group(1)
        
        # Validate test name in correct domain
        domain = 'vector' if is_vector else 'scalar'
        test_field = 'accuracy' if test_type == 'accuracy' else 'bench'

        # Check if the test name is in the correct domain and field
        expected_pattern = f"'{domain}': {{.*'{test_field}': '{expected_test_name}'"
        if not re.search(expected_pattern, entry, re.DOTALL):
            return True, False, f"Test name '{expected_test_name}' not found in '{domain}':'{test_field}' field"

        # Check if both scalar and vector have non-None entries for this test type
        opposite_domain = 'scalar' if is_vector else 'vector'
        # Pattern to match a quoted string (not None) in the opposite domain
        opposite_pattern = f"'{opposite_domain}':\\s*{{[^}}]*'{test_field}':\\s*'([^']+)'"
        opposite_match = re.search(opposite_pattern, entry, re.DOTALL)
        
        # Also check if opposite domain has None explicitly
        opposite_none_pattern = f"'{opposite_domain}':\\s*{{[^}}]*'{test_field}':\\s*None"
        opposite_has_none = re.search(opposite_none_pattern, entry, re.DOTALL)
        
        # Special case: If both scalar and vector tests exist (both are not None),
        # the lib should be the scalar library
        if opposite_match and not opposite_has_none:
            # Both domains have non-None tests - this is the special case
            # In this case, the lib should be the scalar version (without _hvx suffix)
            scalar_lib = lib_name.replace('_hvx', '')
            # Check if actual_lib starts with scalar_lib (to handle subdirectories)
            if not actual_lib.startswith(scalar_lib):
                return True, False, f"When both scalar and vector tests exist, lib should start with '{scalar_lib}' but found '{actual_lib}'"
        else:
            # Normal case: only one domain has tests (the other has None)
            # Validate library matches expected (allowing for subdirectories)
            # The actual_lib should start with the expected lib_name
            if not actual_lib.startswith(lib_name):
                return True, False, f"Incorrect library. Expected '{lib_name}' (or subdirectory) but found '{actual_lib}'"

        return True, True, None

    except Exception as e:
        return True, False, f"Error parsing entry: {str(e)}"

def generate_output_json(scalar_libs, hvx_libs):
    """
    Generate the output JSON configuration.

    Args:
        scalar_libs (set): Set of scalar library names
        hvx_libs (set): Set of HVX library names

    Returns:
        dict: Configuration dictionary
    """
    output = {
        "scalar": {
            "enabled": len(scalar_libs) > 0,
            "libs": sorted(list(scalar_libs))
        },
        "hvx": {
            "enabled": len(hvx_libs) > 0,
            "libs": sorted(list(hvx_libs))
        }
    }
    return output

def main():
    parser = argparse.ArgumentParser(
        allow_abbrev=False,
        formatter_class=argparse.ArgumentDefaultsHelpFormatter,
        description="Validate test cases in dictionary_kernels.py and generate configuration from modified files"
    )

    parser.add_argument(
        'modified_file',
        help='Path to modified_files.txt file containing list of changed files'
    )

    args = parser.parse_args()

    print("QHL Test Case Validation Script")
    print("=" * 50)

    # Parse modified_files.txt file to get test files and check if dictionary is modified
    print(f"\nParsing modified file: {args.modified_file}")
    test_files, dict_modified = parse_modified_file(args.modified_file)

    if not test_files:
        print("No test files found in modified_files.txt!")
        sys.exit(1)

    print(f"Found {len(test_files)} test files in modified_files.txt")

    # Note if dictionary_kernels.py is modified (informational only)
    if dict_modified:
        print("dictionary_kernels.py is in the modified files list")
    else:
        print("dictionary_kernels.py is NOT in the modified files list")

    # Validate all test files
    valid_files = []
    validation_errors = []

    for file_path in test_files:
        print(f"\nValidating: {file_path}")

        # Check if file exists
        if not os.path.exists(file_path):
            print(f"  File does not exist: {file_path}")
            validation_errors.append(f"File does not exist: {file_path}")
            continue

        # Validate directory path
        is_valid_path, directory_type, lib_name = validate_file_path(file_path)
        if not is_valid_path:
            print(f"  Invalid directory path: {file_path}")
            print(f"    Must be in one of: {', '.join(VALID_PATH_PATTERNS)}")
            continue

        # Validate file name
        file_name = os.path.basename(file_path)
        is_valid_name, test_type, function_name = validate_file_name(file_name)
        if not is_valid_name:
            print(f"  Invalid file name: {file_name}")
            print("  Must start with 'bench_' or 'test_'")
            continue

        print(f"  ✓ Valid file")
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
        print("\n✗ No valid files found!")
        sys.exit(1)

    print(f"\n✓ Found {len(valid_files)} valid test files")

    # Read dictionary_kernels.py
    print("\nReading dictionary_kernels.py...")
    dict_content = read_dictionary_kernels()
    print("  ✓ Dictionary loaded successfully")

    # Validate each test case in dictionary
    print("\n" + "=" * 50)
    print("VALIDATING TEST CASES IN DICTIONARY")
    print("=" * 50)

    scalar_libs = set()
    hvx_libs = set()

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
            print(f"  ✗ {error_msg}")
            validation_errors.append(f"{qhl_key}: {error_msg}")
        elif not is_correct:
            print(f"  ✗ {error_msg}")
            validation_errors.append(f"{qhl_key}: {error_msg}")
        else:
            print(f"  ✓ Test case correctly added to dictionary")
            # Add library to appropriate set
            if is_vector:
                hvx_libs.add(lib_name)
            else:
                scalar_libs.add(lib_name)

    # Report validation results
    print("\n" + "=" * 50)
    print("VALIDATION SUMMARY")
    print("=" * 50)

    if validation_errors:
        print(f"\n✗ Found {len(validation_errors)} validation error(s):\n")
        for error in validation_errors:
            print(f"  • {error}")
        print("\nPlease fix the dictionary_kernels.py entries and try again.")
        sys.exit(1)
    else:
        print(f"\n✓ All {len(valid_files)} test cases are correctly added to dictionary!")

    # Generate and output JSON configuration
    print("\n" + "=" * 50)
    print("CONFIGURATION OUTPUT")
    print("=" * 50)

    output_config = generate_output_json(scalar_libs, hvx_libs)
    
    print("\nGenerated Configuration:")
    print(json.dumps(output_config, indent=2))

    # Optionally write to file
    output_file = "test_config.json"
    with open(output_file, 'w') as f:
        json.dump(output_config, f, indent=2)
    print(f"\n✓ Configuration written to: {output_file}")

    print("\n" + "=" * 50)
    print("Script completed successfully!")
    print("=" * 50)

if __name__ == '__main__':
    main()
