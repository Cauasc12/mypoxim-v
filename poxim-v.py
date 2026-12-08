#!/usr/bin/env python3
#
# Poxim-V output checker
# 
# (C) Copyright 2026 Bruno Otavio Piedade Prado
#
# This file is part of Poxim-V.
#
# Poxim-V is free software: you can redistribute it and/or modify
# it under the terms of the GNU General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# Poxim-V is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU General Public License
# along with Poxim-V.  If not, see <https://www.gnu.org/licenses/>.
#

# Command line argument parsing
import argparse
# Path library
from pathlib import Path
# Command line arguments
import sys

# Poxim-V sequential/branch unconditional instruction
class sequential_unconditional:
    def __init__(self):
        self.__address = set()
        self.__operand = set()
    def __str__(self):
        return "counter=" + str(len(self.__address)) + ",operand=" + str(len(self.__operand))
    def check(self, n_instruction, n_operand):
        return len(self.__address) >= n_instruction and len(self.__operand) >= n_operand
    def set_address(self, address):
        self.__address.add(address)
    def set_operand(self, operand):
        self.__operand.add(operand)
# Poxim-V branch conditional instruction
class conditional(sequential_unconditional):
    def __init__(self):
        sequential_unconditional.__init__(self)
        self.__not_taken = set()
        self.__taken = set()
    def __str__(self):
        return "counter=" + str(len(self._sequential_unconditional__address)) + ",operand=" + str(len(self._sequential_unconditional__operand)) + ",not_taken=" + str(len(self.__not_taken)) + ",taken=" + str(len(self.__taken))
    def check(self, n_instruction, n_operand, n_taken):
        return len(self._sequential_unconditional__address) >= n_instruction and len(self._sequential_unconditional__operand) >= n_operand and len(self.__not_taken) >= n_taken and len(self.__taken) >= n_taken
    def set_not_taken(self, address):
        self.__not_taken.add(address)
    def set_taken(self, address):
        self.__taken.add(address)
# Poxim-V register counter
class register():
    def __init__(self):
        self.__counter = 0
    def __str__(self):
        return "counter=" + str(self.__counter)
    def check(self, n_register):
        return self.__counter >= n_register
    def increment(self):
        self.__counter += 1
# Poxim-V no operand instruction
class no_operand():
    def __init__(self):
        self.__address = set()
    def __str__(self):
        return "counter=" + str(len(self.__address))
    def check(self, n_instruction):
        return len(self.__address) >= n_instruction
    def set_address(self, address):
        self.__address.add(address)
# Poxim-V trap event
class trap:
    def __init__(self):
        self.__cause = set()
        self.__epc = set()
        self.__tval = set()
    def __str__(self):
        return "cause=" + str(len(self.__cause)) + ",epc=" + str(len(self.__epc)) + ",tval=" + str(len(self.__tval))
    def check(self, n_cause, n_epc, n_tval):
        return len(self.__cause) >= n_cause and len(self.__epc) >= n_epc and len(self.__tval) >= n_tval
    def set_cause(self, cause):
        self.__cause.add(cause)
    def set_epc(self, epc):
        self.__epc.add(epc)
    def set_tval(self, tval):
        self.__tval.add(tval)
# Poxim-V cache monitor
class cache:
    def __init__(self):
        self.__access = set()
        self.__line = set()
    def __str__(self):
        return "access=" + str(len(self.__access)) + ",line=" + str(len(self.__line))
    def check(self, n_access, n_line):
        return len(self.__access) >= n_access and len(self.__line) >= n_line
    def set_access(self, access):
        self.__access.add(access)
    def set_line(self, line):
        self.__line.add(line)
# Poxim-V version 1 constraints
POXIMV1_N_INSTRUCTION = 5
POXIMV1_N_OPERAND = 8
POXIMV1_N_REGISTER = 13
POXIMV1_N_TAKEN = 2
# Poxim-V version 1 dictionary
POXIMV1 = {
    "lb": sequential_unconditional(),
    "lh": sequential_unconditional(),
    "lw": sequential_unconditional(),
    "lbu": sequential_unconditional(),
    "lhu": sequential_unconditional(),
    "sb": sequential_unconditional(),
    "sh": sequential_unconditional(),
    "sw": sequential_unconditional(),
    "slli": sequential_unconditional(),
    "srli": sequential_unconditional(),
    "srai": sequential_unconditional(),
    "sll": sequential_unconditional(),
    "srl": sequential_unconditional(),
    "sra": sequential_unconditional(),
    "slt": sequential_unconditional(),
    "sltu": sequential_unconditional(),
    "add": sequential_unconditional(),
    "sub": sequential_unconditional(),
    "and": sequential_unconditional(),
    "or": sequential_unconditional(),
    "xor": sequential_unconditional(),
    "mul": sequential_unconditional(),
    "mulh": sequential_unconditional(),
    "mulhsu": sequential_unconditional(),
    "mulhu": sequential_unconditional(),
    "div": sequential_unconditional(),
    "divu": sequential_unconditional(),
    "rem": sequential_unconditional(),
    "remu": sequential_unconditional(),
    "auipc": sequential_unconditional(),
    "lui": sequential_unconditional(),
    "addi": sequential_unconditional(),
    "andi": sequential_unconditional(),
    "slti": sequential_unconditional(),
    "sltiu": sequential_unconditional(),
    "ori": sequential_unconditional(),
    "xori": sequential_unconditional(),
    "beq": conditional(),
    "bne": conditional(),
    "blt": conditional(),
    "bge": conditional(),
    "bltu": conditional(),
    "bgeu": conditional(),
    "jalr": sequential_unconditional(),
    "jal": sequential_unconditional(),
    "register": {
        "zero": register(),
        "ra": register(),
        "sp": register(),
        "gp": register(),
        "tp": register(),
        "t0": register(),
        "t1": register(),
        "t2": register(),
        "s0": register(),
        "s1": register(),
        "a0": register(),
        "a1": register(),
        "a2": register(),
        "a3": register(),
        "a4": register(),
        "a5": register(),
        "a6": register(),
        "a7": register(),
        "s2": register(),
        "s3": register(),
        "s4": register(),
        "s5": register(),
        "s6": register(),
        "s7": register(),
        "s8": register(),
        "s9": register(),
        "s10": register(),
        "s11": register(),
        "t3": register(),
        "t4": register(),
        "t5": register(),
        "t6": register()
    }
}
# Poxim-V version 2 constraints
POXIMV2_N_TVAL = 1
POXIMV2_N_CAUSE = 1
POXIMV2_N_EPC = 3
POXIMV2_N_CSR = 5
POXIMV2_N_INSTRUCTION = 8
POXIMV2_N_OPERAND = 13
POXIMV2_N_REGISTER = 21
POXIMV2_N_TAKEN = 4
# Poxim-V version 2 dictionary
POXIMV2 = {
    "ecall": no_operand(),
    "mret": no_operand(),
    "csrrw": sequential_unconditional(),
    "csrrs": sequential_unconditional(),
    "csrrc": sequential_unconditional(),
    "csrrwi": sequential_unconditional(),
    "csrrsi": sequential_unconditional(),
    "csrrci": sequential_unconditional(),
    "instruction_fault": trap(),
    "illegal_instruction": trap(),
    "load_fault": trap(),
    "store_fault": trap(),
    "environment_call": trap(),
    "software": trap(),
    "timer": trap(),
    "external": trap(),
    "csr": {
        "mstatus": register(),
        "mie": register(),
        "mtvec": register(),
        "mepc": register(),
        "mcause": register(),
        "mtval": register(),
        "mip": register()
    }
}
# Poxim-V version 3 constraints
POXIMV3_N_ACCESS = 128
POXIMV3_N_LINE = 8
# Poxim-V version 3 dictionary
POXIMV3 = {
    "drh": cache(),
    "drm": cache(),
    "dwh": cache(),
    "dwm": cache(),
    "irh": cache(),
    "irm": cache()
}
# Process output data
def process_data(constraints, data):
    # Iterating over instruction from output
    for instruction in data:
        # Splitting by space
        tokens = instruction.split()
        # Retrieving data
        address, mnemonic = tokens[0].split(":")
        operand = tokens[1].split(",") if len(tokens) > 1 else ""
        result = tokens[2] if len(tokens) > 2 else ""
        if mnemonic in constraints["POXIMV"]:
            # Retrieving mnemonic entry
            entry = constraints["POXIMV"][mnemonic]
            # Retrieving entry type
            match entry:
                # Conditional instruction
                case conditional():
                    # Retrieving branch status
                    if "=0->" in result:
                        entry.set_not_taken(address)
                    elif "=1->" in result:
                        entry.set_taken(address)
                    # Setting instruction address
                    entry.set_address(address)
                    # Setting operand value to set
                    for value in operand: entry.set_operand(value)
                # Sequential/unconditional instruction
                case sequential_unconditional():
                    # Setting instruction address
                    entry.set_address(address)
                    # Setting operand value to set
                    for value in operand: entry.set_operand(value)
                # No operand instruction
                case no_operand():
                    # Setting instruction address
                    entry.set_address(address)
                # Trap event
                case trap():
                    # Retrieving results
                    result, operand = operand, result
                    entry.set_cause(result[0].split("=")[1])
                    entry.set_epc(result[1].split("=")[1])
                    entry.set_tval(result[2].split("=")[1])
                # Cache monitor
                case cache():
                    # Setting cache address
                    entry.set_access(operand[0])
                    # Setting operand value to set
                    entry.set_line(result.split(",")[0].split("=")[1])
        # Iterating over values
        for value in operand:
            # Checking if operand is GPR
            if value in constraints["POXIMV"]["register"]:
                # Incrementing register counter
                constraints["POXIMV"]["register"][value].increment()
            # Checking if operand is CSR
            if "csr" in constraints["POXIMV"] and value in constraints["POXIMV"]["csr"]:
                # Incrementing register counter
                constraints["POXIMV"]["csr"][value].increment()
# Poxim-V coverage checker
def coverage_checker(constraints, data, poximv):
    # Coverage output
    coverage_output = ""
    # Setting error to false
    error = False
    # Processing output data
    process_data(constraints, data)
    # Iterating over mnemonics excluding csr, register and trap entries
    for mnemonic in { mnemonic: data for mnemonic, data in constraints["POXIMV"].items() if mnemonic != "csr" and mnemonic != "register" }:
        # Retrieving mnemonic entry
        entry = constraints["POXIMV"][mnemonic]
        # Retrieving entry type
        match entry:
            # Conditional instruction
            case conditional():
                status = entry.check(constraints["N_INSTRUCTION"], constraints["N_OPERAND"], constraints["N_TAKEN"])
            # Sequential/unconditional instruction
            case sequential_unconditional():
                status = entry.check(constraints["N_INSTRUCTION"], constraints["N_OPERAND"])
            # No operand instruction
            case no_operand():
                status = entry.check(constraints["N_INSTRUCTION"])
            # Trap event
            case trap():
                status = entry.check(constraints["N_CAUSE"], constraints["N_EPC"], constraints["N_TVAL"])
            # Cache monitor
            case cache():
                status = entry.check(constraints["N_ACCESS"], constraints["N_LINE"])
        # Updating information on error
        if not status:
            coverage_output += "|" + ("error| " + mnemonic.ljust(20) + "[" + str(entry) + "]").ljust(112) + "|\n"
        # Updating error status
        error = error or not status
    # Retrieving GPR and CSR entries
    gpr_csr = constraints["POXIMV"]["register"] | constraints["POXIMV"]["csr"] if "csr" in constraints["POXIMV"] else { }
    # Iterating over registers
    for name in gpr_csr:
        # Retrieving entry
        status = gpr_csr[name].check(constraints["N_CSR" if name in gpr_csr else "N_REGISTER"])
        # Outputting information on error
        if not status:
            coverage_output += "|" + ("error| " + name.ljust(20) + "[" + str(gpr_csr[name]) + "]").ljust(112) + "|\n"
        # Updating error status
        error = error or not status
    # Checking for non empty output
    if coverage_output:
        # Outputting diff
        print("\n " + "-" * 112 + " ")
        print("|" + ("poximv" + str(poximv) + " coverage").center(112) + "|")
        print(" " + "-" * 112 + " ")
        print(coverage_output, end = "")
        print(" " + "-" * 112 + " ")
    # Returning error status
    return error
# Poxim-V output compare
def compare(expected, output, name_expected, name_output):
    # Difference counter
    counter = 0
    # Diff output
    diff_output = ""
    # Retrieving maximum number of lines
    n = max(len(expected), len(output))
    # Iterating over lines
    for i in range(n):
        # Retrieving lines
        expected_line = expected[i] if i < len(expected) else ""
        output_line = output[i] if i < len(output) else ""
        # Checking for unexpected output
        if expected_line.split() != output_line.split():
            # Diff separator
            diff = "<" if not output_line else ">" if not expected_line else "|"
            # Incrementing counter
            counter += 1
            # Updating diff output
            diff_output += "|" + str(i + 1).rjust(6) + "| " + expected_line.rstrip("\n").ljust(50)[:50] + " " + diff + " " + output_line.rstrip("\n").ljust(50)[:50] + " |\n"
    # Checking for non empty output
    if diff_output:
        # Outputting diff
        print("\n " + "-" * 112 + " ")
        print("|" + ("diff -wy " + name_expected.replace("_golden", "") + " " + name_output).center(112) + "|")
        print(" " + "-" * 112 + " ")
        print(diff_output, end = "")
        print(" " + "-" * 112 + " ")
    # Exiting with error if counter > 0
    exit(counter > 0)
# Main function
def main(argv):
    # Error status
    error = False
    # Parsing command line arguments
    parser = argparse.ArgumentParser(
        description = "A Poxim-V output checker",
        usage = "%(prog)s expected output\n"
                "       %(prog)s --poximv{1,2,3} output",
        epilog = "examples:\n"
                 "  %(prog)s expected output\n"
                 "  %(prog)s --poximv1 output",
        formatter_class = argparse.RawDescriptionHelpFormatter
    )
    parser.error = lambda message: (
        parser.print_usage(sys.stderr),
        parser.exit(2, f"{parser.prog}: error: {message}\n"),
    )
    group = parser.add_mutually_exclusive_group()
    parser.add_argument("expected", nargs = "?", help = "Expected output file for comparison", metavar = "expected")
    group.add_argument("--poximv1", action="store_true", help = "Version 1")
    group.add_argument("--poximv2", action="store_true", help = "Version 2")
    group.add_argument("--poximv3", action="store_true", help = "Version 3")
    parser.add_argument("output", help = "Generated output file for correctness/coverage check", metavar = "output")
    parser_args = parser.parse_args(argv[1:])
    poximv = 1 if parser_args.poximv1 else 2 if parser_args.poximv2 else 3 if parser_args.poximv3 else None
    if not (parser_args.expected is not None and poximv is None) and not (parser_args.expected is None and poximv is not None):
        parser.error("invalid arguments")
    # Reading output trace file(s)
    expected = open(parser_args.expected, "r").readlines() if parser_args.expected is not None else None
    output = open(parser_args.output, "r").readlines()
    # Checking Poxim-V version
    match poximv:
        # Poxim-V version 1
        case 1:
            # Calling coverage checker
            error = coverage_checker({ "N_INSTRUCTION": POXIMV1_N_INSTRUCTION, "N_OPERAND": POXIMV1_N_OPERAND, "N_REGISTER": POXIMV1_N_REGISTER, "N_TAKEN": POXIMV1_N_TAKEN, "POXIMV": POXIMV1 }, output, poximv)
        # Poxim-V version 2
        case 2:
            # Calling coverage checker
            error = coverage_checker({ "N_TVAL": POXIMV2_N_TVAL, "N_CAUSE": POXIMV2_N_CAUSE, "N_EPC": POXIMV2_N_EPC, "N_CSR": POXIMV2_N_CSR, "N_INSTRUCTION": POXIMV2_N_INSTRUCTION, "N_OPERAND": POXIMV2_N_OPERAND, "N_REGISTER": POXIMV2_N_REGISTER, "N_TAKEN": POXIMV2_N_TAKEN, "POXIMV": POXIMV1 | POXIMV2 }, output, poximv)
        # Poxim-V version 3
        case 3:
            # Calling coverage checker
            error = coverage_checker({ "N_ACCESS": POXIMV3_N_ACCESS, "N_LINE": POXIMV3_N_LINE, "N_TVAL": POXIMV2_N_TVAL, "N_CAUSE": POXIMV2_N_CAUSE, "N_EPC": POXIMV2_N_EPC, "N_CSR": POXIMV2_N_CSR, "N_INSTRUCTION": POXIMV2_N_INSTRUCTION, "N_OPERAND": POXIMV2_N_OPERAND, "N_REGISTER": POXIMV2_N_REGISTER, "N_TAKEN": POXIMV2_N_TAKEN, "POXIMV": POXIMV1 | POXIMV2 | POXIMV3 }, output, poximv)
        # Comparing expected vs output
        case _:
            compare(expected, output, Path(parser_args.expected).name, Path(parser_args.output).name)
    # Exiting with error status
    exit(error)
# Main function entry
if __name__ == "__main__":
    # Calling main passing command line arguments
    main(sys.argv)
