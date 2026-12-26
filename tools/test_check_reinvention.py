# Self-test for check_reinvention.py: the gate's allowlists and its positive rules.
#   python -I tools\test_check_reinvention.py
# Runs the gate on small temporary samples and checks its verdict. Each case names the rule it
# guards (libjpeg pointer types are not CRT thunks, a real CRT thunk still is, decompiler
# temporaries are still caught).
import os
import subprocess
import sys
import tempfile

GATE = os.path.join(os.path.dirname(os.path.abspath(__file__)), 'check_reinvention.py')

# (name, source, expected return code)
CASES = [
    ('clean',
     '#include <string>\nint Add(int a, int b) { return a + b; }\n',
     0),
    ('libjpeg pointer types are not CRT thunks',
     'struct jpeg_common_struct;\n'
     'typedef struct jpeg_common_struct* j_common_ptr;\n'
     'typedef struct jpeg_compress_struct* j_compress_ptr;\n'
     'typedef struct jpeg_decompress_struct* j_decompress_ptr;\n'
     'void Exit(j_common_ptr c, j_compress_ptr k, j_decompress_ptr d) { }\n',
     0),
    ('a real CRT jump thunk is flagged',
     'extern "C" void* __cdecl j_memcpy(void*, const void*, unsigned int);\n',
     1),
    ('a decompiler temporary is flagged',
     'int Total(int n)\n{\n    int v1 = n + 1;\n    return v1;\n}\n',
     1),
]

def main():
    failed = 0
    for name, source, expected in CASES:
        with tempfile.TemporaryDirectory() as d:
            path = os.path.join(d, 'sample.cpp')
            with open(path, 'w') as f:
                f.write(source)
            r = subprocess.run([sys.executable, '-I', GATE, path],
                               capture_output=True, text=True)
        ok = r.returncode == expected
        print(('ok  ' if ok else 'FAIL') + '  ' + name)
        if not ok:
            failed += 1
            print('    expected %d, got %d' % (expected, r.returncode))
            print('    ' + r.stdout.strip().replace('\n', '\n    '))
    print('%d/%d passed' % (len(CASES) - failed, len(CASES)))
    return 1 if failed else 0

if __name__ == '__main__':
    sys.exit(main())
