#!/usr/bin/env python3
# Copyright (c) Qualcomm Technologies, Inc. and/or its subsidiaries.
# SPDX-License-Identifier: BSD-3-Clause-Clear

"""
Script to validate test cases from dictionary_kernels.py and generate configuration.

Usage:
    python verify_test_cases.py <modified_file>

Example:
    python verify_test_cases.py modified_files.txt

The modified_file should contain a list of changed files (one per line).
This script will:
1. Parse the modified file to find test case files
2. Validate that corresponding entries exist in dictionary_kernels.py
3. Output JSON configuration showing which libraries have modified tests
"""

import argparse
import json
import os
import re
import sys

# Valid directory patterns for the unified tests/ folder structure.
# libs/qhl/tests/<lib>/  — no scalar/vector separation.
# qhdsp subfolders cover what was previously split across qhdsp/ and qhdsp_hvx/.
VALID_PATH_PATTERNS = [
    "tests/qhblas",
    "tests/qhcomplex",
    "tests/qhdsp/decimation",
    "tests/qhdsp/error_correction",
    "tests/qhdsp/fft",
    "tests/qhdsp/filters",
    "tests/qhdsp/image_processing",
    "tests/qhdsp/interpolation",
    "tests/qhdsp/lms",
    "tests/qhdsp/sparse_convolution",
    "tests/qhdsp",   # base path for backward compatibility
    "tests/qhmath",
]

# Maps test directory path fragment to the library name used in dictionary_kernels.py.
# All lib names are without _hvx, matching the flat dict entries.
LIB_MAPPING = {
    "tests/qhblas": "qhblas",
    "tests/qhcomplex": "qhcomplex",
    "tests/qhdsp/decimation": "qhdsp/decimation",
    "tests/qhdsp/error_correction": "qhdsp/error_correction",
    "tests/qhdsp/fft": "qhdsp/fft",
    "tests/qhdsp/filters": "qhdsp/filters",
    "tests/qhdsp/image_processing": "qhdsp/image_processing",
    "tests/qhdsp/interpolation": "qhdsp/interpolation",
    "tests/qhdsp/lms": "qhdsp/lms",
    "tests/qhdsp/sparse_convolution": "qhdsp/sparse_convolution",
    "tests/qhdsp": "qhdsp",
    "tests/qhmath": "qhmath",
}


# Every test library, as passed to run_tests.py --test.
ALL_TEST_LIBS = ['qhmath', 'qhblas', 'qhcomplex', 'qhdsp/error_correction', 'qhdsp/filters', 'qhdsp/fft',
                 'qhdsp/decimation', 'qhdsp/interpolation', 'qhdsp/lms', 'qhdsp/image_processing',
                 'qhdsp/sparse_convolution']

QHDSP_SUBLIBS = [lib.split("/", 1)[1] for lib in ALL_TEST_LIBS if lib.startswith("qhdsp/")]

# Files whose change can affect every test (build system, shared test helpers, runner).
GLOBAL_PREFIXES = (
    "scalar/CMakeLists.txt", "scalar/CMakePresets.json", "scalar/src/internal/",
    "vector/CMakeLists.txt", "vector/CMakePresets.json", "vector/inc/internal/",
    "tests/Makefile", "tests/pch.h", "tests/common/", "tests/inc/",
    "tests/qhdsp/common/", "tests/qhdsp/internal/", "tests/qhl_test_runner.py", "tests/run_tests_dsp",
    "scripts/run_tests.py",
)


def _family_libs(family, rest):
    """Map a library family ('qhmath', 'qhdsp_hvx', ...) plus the remaining path to test libs."""
    family = family.replace("_hvx", "")
    if family in ("qhmath", "qhblas", "qhcomplex"):
        return {family}
    if family == "qhdsp":
        sub = rest[0] if rest else ""
        if sub in QHDSP_SUBLIBS:
            return {f"qhdsp/{sub}"}
        return {f"qhdsp/{s}" for s in QHDSP_SUBLIBS}
    return set()


def libs_for_non_test_file(path):
    """
    Return the set of test libs affected by a change to a non-test file
    (kernel source, public header, test data, build/test infrastructure).

    Args:
        path (str): Repo-relative path, e.g. 'qhl/scalar/src/qhmath/qhmath_sin_f.S'
    """
    path = path.replace("\\", "/")
    if not path.startswith("qhl/"):
        return set()
    path = path[len("qhl/"):]

    if path.startswith(GLOBAL_PREFIXES):
        return set(ALL_TEST_LIBS)

    parts = path.split("/")
    # scalar/src/<family>/..., vector/src/<family>_hvx/..., scalar/inc/<family>/..., vector/inc/<family>_hvx/...
    if len(parts) >= 4 and parts[0] in ("scalar", "vector") and parts[1] in ("src", "inc"):
        return _family_libs(parts[2], parts[3:-1])
    # tests/<lib>/test_data/...
    if len(parts) >= 3 and parts[0] == "tests" and "test_data" in parts:
        return _family_libs(parts[1], parts[2:parts.index("test_data")])
    return set()


def parse_modified_file(modified_file_path):
    """
    Parse the modified_files.txt file and extract test files and dictionary file.

    Args:
        modified_file_path (str): Path to the modified_files.txt file

    Returns:
        tuple: (test_files list, dict_modified boolean, set of libs affected by non-test files)
    """
    test_files = []
    dict_modified = False
    source_libs = set()

    if not os.path.exists(modified_file_path):
        print(f"Error: {modified_file_path} not found!")
        sys.exit(1)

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
                print("  Found dictionary_kernels.py in modified files")
                continue

            # Check if it's a test file (starts with test_ or bench_)
            file_name = os.path.basename(normalized_path)
            if (file_name.startswith('test_') or file_name.startswith('bench_')) and \
               (file_name.endswith('.c') or file_name.endswith('.cpp')):
                # Convert to relative path from scripts/ folder.
                # Incoming paths are expected to start with 'qhl/'
                # e.g. qhl/tests/qhmath/test_abs_af.cpp
                if normalized_path.startswith('qhl/'):
                    # Remove 'qhl/' prefix and add '../' to make it relative to scripts/
                    relative_path = '../' + normalized_path[4:]
                    test_files.append(relative_path)
                else:
                    test_files.append(normalized_path)
                continue

            affected = libs_for_non_test_file(normalized_path)
            if affected:
                print(f"  {normalized_path} -> {', '.join(sorted(affected))}")
                source_libs |= affected

    return test_files, dict_modified, source_libs


def validate_file_path(file_path):
    """
    Validate if the file path is in one of the allowed directories.

    Args:
        file_path (str): Path to the file

    Returns:
        tuple: (is_valid, directory_type, lib_name)
    """
    normalized_path = file_path.replace('\\', '/')

    # Match against valid path patterns (more specific patterns listed first)
    for pattern in VALID_PATH_PATTERNS:
        if pattern in normalized_path:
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
        function_name = re.sub(r'^bench_', '', file_name)
        function_name = re.sub(r'\.(c|cpp)$', '', function_name)
        return True, 'benchmark', function_name
    elif file_name.startswith('test_'):
        function_name = re.sub(r'^test_', '', file_name)
        function_name = re.sub(r'\.(c|cpp)$', '', function_name)
        return True, 'accuracy', function_name

    return False, None, None


def generate_expected_test_case(function_name, lib_name, test_type):
    """
    Generate expected test case entry for validation against the flat dictionary.

    Args:
        function_name (str): Function name extracted from file (e.g. 'abs_af')
        lib_name (str): Library name based on directory (e.g. 'qhmath')
        test_type (str): 'accuracy' or 'benchmark'

    Returns:
        tuple: (qhl_key, expected_test_name)
    """
    qhl_key = f'qhl_{function_name}'

    if test_type == 'accuracy':
        expected_test_name = f'test_{function_name}_qhl'
    else:
        expected_test_name = f'bench_{function_name}_qhl'

    return qhl_key, expected_test_name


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


def validate_test_case_in_dictionary(content, qhl_key, expected_test_name, lib_name, test_type):
    """
    Validate if a test case exists in the dictionary with the correct format.

    Args:
        content (str): Dictionary file content
        qhl_key (str): Test case key (e.g. 'qhl_abs_af')
        expected_test_name (str): Expected test name (e.g. 'test_abs_af_qhl')
        lib_name (str): Expected library name (e.g. 'qhmath')
        test_type (str): 'accuracy' or 'benchmark'

    Returns:
        tuple: (exists, is_correct_format, error_message)
    """
    key_pattern = f"'{qhl_key}':"
    if key_pattern not in content:
        return False, False, f"Test case key '{qhl_key}' not found in dictionary"

    try:
        # Extract the entry for this key
        key_index = content.find(key_pattern)
        brace_count = 0
        entry_end = key_index

        for i in range(key_index, len(content)):
            if content[i] == '{':
                brace_count += 1
            elif content[i] == '}':
                brace_count -= 1
                if brace_count == 0:
                    entry_end = i + 1
                    break

        entry = content[key_index:entry_end]

        # --- Validate 'lib' field ---
        lib_match = re.search(r"'lib':\s*'([^']+)'", entry)
        if not lib_match:
            return True, False, "Could not find 'lib' field in entry"

        actual_lib = lib_match.group(1)
        if actual_lib != lib_name:
            return True, False, (
                f"Incorrect library. Expected '{lib_name}' but found '{actual_lib}'"
            )

        # --- Validate accuracy/benchmark field (flat format) ---
        test_field = 'accuracy' if test_type == 'accuracy' else 'benchmark'
        field_pattern = rf"'{test_field}':\s*'{re.escape(expected_test_name)}'"
        if not re.search(field_pattern, entry):
            return True, False, (
                f"'{test_field}' value '{expected_test_name}' not found in entry"
            )

        return True, True, None

    except Exception as e:
        return True, False, f"Error parsing entry: {str(e)}"


def generate_output_json(libs):
    """
    Generate the output JSON configuration.

    Args:
        libs (set): Set of library names that have modified test files

    Returns:
        dict: Configuration dictionary
    """
    return {
        "enabled": len(libs) > 0,
        "libs": sorted(list(libs))
    }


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

    # Parse modified_files.txt
    print(f"\nParsing modified file: {args.modified_file}")
    test_files, dict_modified, source_libs = parse_modified_file(args.modified_file)

    print(f"Found {len(test_files)} test files in modified_files.txt")
    print(f"Found {len(source_libs)} libs affected by kernel/header/infra changes")

    if not test_files:
        write_output_json(source_libs)
        return

    if dict_modified:
        print("dictionary_kernels.py is in the modified files list")
    else:
        print("dictionary_kernels.py is NOT in the modified files list")

    # Validate all test files
    valid_files = []
    validation_errors = []

    for file_path in test_files:
        print(f"\nValidating: {file_path}")

        if not os.path.exists(file_path):
            print(f"  File does not exist: {file_path}")
            validation_errors.append(f"File does not exist: {file_path}")
            continue

        is_valid_path, directory_type, lib_name = validate_file_path(file_path)
        if not is_valid_path:
            print(f"  Invalid directory path: {file_path}")
            print(f"    Must be in one of: {', '.join(VALID_PATH_PATTERNS)}")
            continue

        file_name = os.path.basename(file_path)
        is_valid_name, test_type, function_name = validate_file_name(file_name)
        if not is_valid_name:
            print(f"  Invalid file name: {file_name}")
            print("  Must start with 'bench_' or 'test_'")
            continue

        print("  ✓ Valid file")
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

    if not valid_files and not validation_errors:
        print("\nNo test files in a recognised test directory.")
        write_output_json(source_libs)
        return

    print(f"\n✓ Found {len(valid_files)} valid test files")

    # Read dictionary_kernels.py
    print("\nReading dictionary_kernels.py...")
    dict_content = read_dictionary_kernels()
    print("  ✓ Dictionary loaded successfully")

    # Validate each test case in dictionary
    print("\n" + "=" * 50)
    print("VALIDATING TEST CASES IN DICTIONARY")
    print("=" * 50)

    affected_libs = set(source_libs)

    for file_info in valid_files:
        qhl_key, expected_test_name = generate_expected_test_case(
            file_info['function_name'],
            file_info['lib_name'],
            file_info['test_type']
        )

        print(f"\nValidating: {qhl_key}")
        print(f"  Expected test name: {expected_test_name}")
        print(f"  Library: {file_info['lib_name']}")
        print(f"  Type: {file_info['test_type']}")

        exists, is_correct, error_msg = validate_test_case_in_dictionary(
            dict_content,
            qhl_key,
            expected_test_name,
            file_info['lib_name'],
            file_info['test_type']
        )

        if not exists:
            print(f"  ✗ {error_msg}")
            validation_errors.append(f"{qhl_key}: {error_msg}")
        elif not is_correct:
            print(f"  ✗ {error_msg}")
            validation_errors.append(f"{qhl_key}: {error_msg}")
        else:
            print("  ✓ Test case correctly added to dictionary")
            affected_libs.add(file_info['lib_name'])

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

    write_output_json(affected_libs)


def write_output_json(libs):
    """Print and write test_config.json for the CI workflow."""
    print("\n" + "=" * 50)
    print("CONFIGURATION OUTPUT")
    print("=" * 50)

    output_config = generate_output_json(libs)

    print("\nGenerated Configuration:")
    print(json.dumps(output_config, indent=2))

    output_file = "test_config.json"
    with open(output_file, 'w') as f:
        json.dump(output_config, f, indent=2)
    print(f"\n✓ Configuration written to: {output_file}")

    print("\n" + "=" * 50)
    print("Script completed successfully!")
    print("=" * 50)


if __name__ == '__main__':
    main()
