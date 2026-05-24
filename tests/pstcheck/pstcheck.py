#!/usr/bin/env python3
#
# Strict validator for Personal Storage Table (PST) files
#
# Copyright (C) 2026, grommunio GmbH
#
# Refer to AUTHORS for acknowledgements.
#
# This program is free software: you can redistribute it and/or modify
# it under the terms of the GNU Lesser General Public License as published by
# the Free Software Foundation, either version 3 of the License, or
# (at your option) any later version.
#
# This program is distributed in the hope that it will be useful,
# but WITHOUT ANY WARRANTY; without even the implied warranty of
# MERCHANTABILITY or FITNESS FOR A PARTICULAR PURPOSE.  See the
# GNU General Public License for more details.
#
# You should have received a copy of the GNU Lesser General Public License
# along with this program.  If not, see <https://www.gnu.org/licenses/>.

"""Checks a Unicode PST file against the invariants of [MS-PST].

Usage: pstcheck.py [--level ndb|ltp|msg] [options] FILE

Prints one line per violated invariant:

    E CODE location: description

and exits with the number of violations, capped at 100. Exit status 0 means
that the file holds every invariant of the requested level and of the levels
below it.

Levels:

    ndb   header, allocation pages, density list, node and block BTrees,
          blocks, data trees, subnode trees, reference counts
    ltp   ndb, and heaps, BTrees on heaps, property and table contexts
    msg   ltp, and the objects of the messaging layer

A level is implemented by the module of the same name next to this script,
which provides check( ndb_file, report ). Exit status 124 tells that the
module of the requested level does not exist, 125 that the arguments are
wrong or the file cannot be read, 126 that the check itself failed; none of
these says anything about the file.

A file is judged as a newly written file by default: deviations that
Outlook itself leaves in its files and that readers cope with (reserved
fields in use, outdated density list, pages set aside in the PMap, ...) are
violations too. With --tolerant these named tolerances are printed as
warnings ("W CODE ...") and do not count; use it for files written by
Outlook or by other products. --allow CODE does the same for one code; the
code has to be one of the tolerances that --list-tolerances prints.
"""

import argparse
import importlib
import os
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))

import ndb  # noqa: E402  pylint: disable=wrong-import-position

LEVELS = ("ndb", "ltp", "msg")

EXIT_VIOLATIONS_MAXIMUM = 100
EXIT_NO_LEVEL = 124
EXIT_USAGE = 125
EXIT_INTERNAL = 126


class ArgumentParser(argparse.ArgumentParser):
    """Argument parser whose exit status cannot be mistaken for a number
    of violations."""

    def error(self, message):
        self.print_usage(sys.stderr)
        self.exit(EXIT_USAGE, "%s: error: %s\n" % (self.prog, message))


def available_levels():
    """Returns the levels whose module exists."""
    result = ["ndb"]
    for level in LEVELS[1:]:
        try:
            importlib.import_module(level)
        except ImportError:
            break
        result.append(level)
    return result


def known_tolerances():
    """Returns the named tolerances of the implemented levels as a list of
    ( level, code, description )."""
    result = []
    for level in available_levels():
        tolerances = getattr(importlib.import_module(level), "TOLERANCES", {})
        for code, text in tolerances.items():
            result.append((level, code, text))
    return result


def check_file(path, level="ndb", report=None, check_block_crc=True, measure=False):
    """Checks a file up to the given level.

    Returns the report. Raises ImportError if the module of a level does
    not exist and OSError if the file cannot be read.
    """
    if report is None:
        report = ndb.Report()
    modules = [
        importlib.import_module(name) for name in LEVELS[1 : LEVELS.index(level) + 1]
    ]
    with ndb.NdbFile(path) as ndb_file:
        ndb_file.check(report, check_block_crc=check_block_crc, measure=measure)
        for module in modules:
            if report.fatal:
                break
            module.check(ndb_file, report)
    return report


def main(arguments=None):
    """Runs the command line tool. Returns the exit status."""
    parser = ArgumentParser(
        description="Checks a Unicode PST file against the invariants of "
        "[MS-PST]. The exit status is the number of violations "
        "(at most %d)." % EXIT_VIOLATIONS_MAXIMUM
    )
    parser.add_argument(
        "--level",
        "-l",
        choices=LEVELS,
        default="ndb",
        help="highest level to check (default: ndb)",
    )
    parser.add_argument(
        "--tolerant",
        "-t",
        action="store_true",
        help="report the named tolerances of files written by Outlook or "
        "other products as warnings instead of violations",
    )
    parser.add_argument(
        "--allow",
        "-a",
        action="append",
        default=[],
        metavar="CODE",
        help="report this tolerance as a warning (can be repeated, takes "
        "a comma separated list)",
    )
    parser.add_argument(
        "--no-block-crc",
        action="store_true",
        help="do not compute the CRC of the block data, the only check "
        "that reads the whole file",
    )
    parser.add_argument(
        "--measure",
        "-m",
        action="store_true",
        help="print measurements: BT page fill, form of the density list, "
        "cRef of SLBLOCKs below SIBLOCKs, FMap pages",
    )
    parser.add_argument(
        "--max-lines",
        type=int,
        default=ndb.DEFAULT_LINES_PER_CODE,
        metavar="N",
        help="print at most N lines per code, 0 for all (default: "
        "%(default)d); the exit status counts all",
    )
    parser.add_argument(
        "--quiet",
        "-q",
        action="store_true",
        help="print violations only, no warnings and no summary",
    )
    parser.add_argument(
        "--list-levels",
        action="store_true",
        help="print the levels that are implemented and exit",
    )
    parser.add_argument(
        "--list-tolerances",
        action="store_true",
        help="print the named tolerances of the implemented levels and exit",
    )
    parser.add_argument("file", nargs="?", metavar="FILE")
    options = parser.parse_args(arguments)

    if options.list_levels:
        print(" ".join(available_levels()))
        return 0
    if options.list_tolerances:
        for level, code, text in known_tolerances():
            print("%s %s: %s" % (level, code, text))
        return 0
    if options.file is None:
        parser.error("the following arguments are required: FILE")
    if options.max_lines < 0:
        parser.error("--max-lines must not be negative")

    allowed = set()
    for value in options.allow:
        allowed.update(code.strip() for code in value.split(",") if code.strip())
    unknown = allowed.difference(code for _, code, _ in known_tolerances())
    if unknown:
        parser.error(
            "--allow: %s: not a tolerance, see --list-tolerances"
            % (", ".join(sorted(unknown)))
        )
    report = ndb.Report(
        lines_per_code=options.max_lines,
        tolerant=options.tolerant,
        allowed=allowed,
        show_warnings=not options.quiet,
    )
    try:
        check_file(
            options.file,
            options.level,
            report,
            check_block_crc=not options.no_block_crc,
            measure=options.measure,
        )
    except ImportError as exception:
        sys.stderr.write(
            "%s: level %s is not implemented: %s\n"
            % (parser.prog, options.level, exception)
        )
        return EXIT_NO_LEVEL
    except (OSError, ValueError) as exception:
        sys.stderr.write("%s: %s: %s\n" % (parser.prog, options.file, exception))
        return EXIT_USAGE
    except Exception as exception:  # pylint: disable=broad-except
        # An uncaught exception would end the interpreter with status 1,
        # which reads as one violation
        sys.stdout.flush()
        sys.stderr.write(
            "%s: %s: internal error: %s: %s\n"
            % (parser.prog, options.file, type(exception).__name__, exception)
        )
        return EXIT_INTERNAL
    if not options.quiet:
        print(
            "%s: level %s: %d violations, %d warnings"
            % (options.file, options.level, report.violations, report.warnings)
        )
    sys.stdout.flush()
    return min(report.violations, EXIT_VIOLATIONS_MAXIMUM)


if __name__ == "__main__":
    sys.exit(main())
