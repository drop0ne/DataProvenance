import sys
from provenance import stamp

if __name__ == "__main__":
    try:
        if len(sys.argv) not in (3, 4):
            raise ValueError("usage: stamp DATASET STEP [PARENT]")
        line = stamp(sys.stdin.buffer, *sys.argv[1:])
        sys.stdout.buffer.write(line.encode("ascii"))
        sys.stdout.buffer.flush()
    except ValueError as exc:
        print(exc, file=sys.stderr)
        sys.exit(2)
    except (OSError, MemoryError, RuntimeError) as exc:
        print("DP1 failure", exc, file=sys.stderr)
        try:
            sys.stdout.buffer.close()
        except OSError:
            pass
        sys.exit(1)
