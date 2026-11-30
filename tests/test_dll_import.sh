#!/bin/sh
# Checks that the test sources can be linked against the library when it is
# used as a DLL.
#
# The Visual Studio test projects define LIBPFF_DLL_IMPORT and link the import
# library of the DLL, which only provides the functions of the public API.
# This script compiles every test source the same way and fails if an object
# file refers to a function of the library that the public headers do not
# declare, which would be an unresolved external symbol on Windows.
#
# Usage: test_dll_import.sh SOURCE_DIRECTORY [ BUILD_DIRECTORY ]
#
# The environment variables CC, CPPFLAGS and NM are used when set.

EXIT_SUCCESS=0;
EXIT_FAILURE=1;
EXIT_IGNORE=77;

SOURCE_DIRECTORY="$1";
BUILD_DIRECTORY="${2:-.}";

if test -z "${SOURCE_DIRECTORY}" || test ! -d "${SOURCE_DIRECTORY}";
then
	echo "Usage: test_dll_import.sh SOURCE_DIRECTORY [ BUILD_DIRECTORY ]";

	exit ${EXIT_FAILURE};
fi

CC="${CC:-cc}";
NM="${NM:-nm}";

TOP_SOURCE_DIRECTORY="${SOURCE_DIRECTORY}/..";
TOP_BUILD_DIRECTORY="${BUILD_DIRECTORY}/..";

TEMPORARY_DIRECTORY=$(mktemp -d "${TMPDIR:-/tmp}/pff_test_dll_import.XXXXXX" 2>/dev/null);

if test -z "${TEMPORARY_DIRECTORY}" || test ! -d "${TEMPORARY_DIRECTORY}";
then
	echo "Unable to create temporary directory, DLL import check skipped.";

	exit ${EXIT_IGNORE};
fi

trap 'rm -rf "${TEMPORARY_DIRECTORY}"' 0;
trap 'exit ${EXIT_FAILURE}' 1 2 15;

# The check needs a compiler that defines __GNUC__, since the tests of the
# internal functions are only built by such a compiler, and one that accepts
# a function-like macro on the command line to discard __declspec.
cat > "${TEMPORARY_DIRECTORY}/probe.c" <<EOT
#if !defined( __GNUC__ ) || defined( _WIN32 ) || defined( __CYGWIN__ )
#error unsupported compiler
#endif
__declspec(dllimport) int probe_function( void );
int probe_caller( void ) { return( probe_function() ); }
EOT

${CC} '-D__declspec(x)=' -O0 -c "${TEMPORARY_DIRECTORY}/probe.c" -o "${TEMPORARY_DIRECTORY}/probe.o" >/dev/null 2>&1;

if test $? -ne 0 || ! ${NM} -u "${TEMPORARY_DIRECTORY}/probe.o" 2>/dev/null | grep 'probe_function' >/dev/null;
then
	echo "Unsupported compiler or nm, DLL import check skipped.";

	exit ${EXIT_IGNORE};
fi

# Determine the names the public headers declare.
PUBLIC_HEADERS="";

for DIRECTORY in "${TOP_BUILD_DIRECTORY}/include" "${TOP_SOURCE_DIRECTORY}/include";
do
	for HEADER in "${DIRECTORY}"/libpff.h "${DIRECTORY}"/libpff/*.h;
	do
		if test -f "${HEADER}";
		then
			PUBLIC_HEADERS="${PUBLIC_HEADERS} ${HEADER}";
		fi
	done
done

if test -z "${PUBLIC_HEADERS}";
then
	echo "Missing public headers, DLL import check skipped.";

	exit ${EXIT_IGNORE};
fi

# The public headers are a list of files
# shellcheck disable=SC2086
cat ${PUBLIC_HEADERS} | tr -c 'A-Za-z0-9_' '\n' | grep '^libpff_' | sort -u > "${TEMPORARY_DIRECTORY}/public_symbols";

RESULT=${EXIT_SUCCESS};
NUMBER_OF_SOURCES=0;

for SOURCE in "${SOURCE_DIRECTORY}"/pff_test_*.c;
do
	if test ! -f "${SOURCE}";
	then
		continue;
	fi
	NAME=$(basename "${SOURCE}" .c);
	OBJECT="${TEMPORARY_DIRECTORY}/${NAME}.o";

	# No optimization is used so that unreferenced functions are retained,
	# like in the debug configuration of the Visual Studio projects.
	# The compiler and the preprocessor flags consist of several words
	# shellcheck disable=SC2086
	${CC} -DHAVE_CONFIG_H -DLIBPFF_DLL_IMPORT '-D__declspec(x)=' ${CPPFLAGS} -I"${SOURCE_DIRECTORY}" -O0 -w -c "${SOURCE}" -o "${OBJECT}" > "${TEMPORARY_DIRECTORY}/${NAME}.log" 2>&1;

	if test $? -ne 0;
	then
		echo "Unable to compile: ${NAME}.c with LIBPFF_DLL_IMPORT:";
		sed 20q "${TEMPORARY_DIRECTORY}/${NAME}.log";

		RESULT=${EXIT_FAILURE};

		continue;
	fi
	NUMBER_OF_SOURCES=$((NUMBER_OF_SOURCES + 1));

	${NM} -u "${OBJECT}" | sed 's/^.*[ 	]//;s/^_*libpff_/libpff_/' | grep '^libpff_' | sort -u > "${TEMPORARY_DIRECTORY}/${NAME}.symbols";

	INTERNAL_SYMBOLS=$(comm -23 "${TEMPORARY_DIRECTORY}/${NAME}.symbols" "${TEMPORARY_DIRECTORY}/public_symbols");

	if test -n "${INTERNAL_SYMBOLS}";
	then
		echo "${NAME}.c uses internal functions when built with LIBPFF_DLL_IMPORT:";

		for SYMBOL in ${INTERNAL_SYMBOLS};
		do
			echo "	${SYMBOL}";
		done
		RESULT=${EXIT_FAILURE};
	fi
	rm -f "${OBJECT}";
done

if test "${NUMBER_OF_SOURCES}" -eq 0;
then
	echo "Missing test sources in: ${SOURCE_DIRECTORY}";

	exit ${EXIT_FAILURE};
fi

if test ${RESULT} -eq ${EXIT_SUCCESS};
then
	echo "DLL import check of ${NUMBER_OF_SOURCES} test sources	(PASS)";
else
	echo "DLL import check of ${NUMBER_OF_SOURCES} test sources	(FAIL)";
fi

exit ${RESULT};
