# Example programs

Each example reads its data with `INPUT`, so it can be run interactively (type the numbers, separated by spaces or newlines) or with the sample input stored next to it:

```bash
./build/lispInterpreter examples/factorial.txt < examples/factorial.in
```

| Program | What it computes | Sample input (`.in`) | Output (`.out`) |
|---|---|---|---|
| `factorial.txt` | `n!` | `20` | `2432902008176640000` |
| `fibonacci.txt` | the first `count` Fibonacci numbers, one per line | `15` | `0`, `1`, `1`, `2`, ... `377` |
| `primes.txt` | the prime numbers up to `limit`, by trial division | `50` | `2`, `3`, `5`, ... `47` |
| `gcd.txt` | greatest common divisor of `a` and `b` (Euclid's algorithm) | `1071 462` | `21` |
| `collatz.txt` | number of steps of the Collatz sequence from `n` down to 1 | `27` | `111` |
| `power.txt` | `base` raised to `exponent` | `3 30` | `205891132094649` |

The language has no remainder operator: `gcd.txt`, `primes.txt` and `collatz.txt` obtain `a mod b` as `a - (a / b) * b`, using the fact that `DIV` truncates.

`IF` always needs both branches, so `primes.txt` uses an assignment that changes nothing as its "do nothing" branch.

With a larger input the results leave the 64-bit range and the interpreter stops with an error instead of printing a wrong number, for example `21` for `factorial.txt`:

```
(ERROR in evaluator: Integer overflow in MUL. )
```

The test suite runs every example with its `.in` file and compares the result with the `.out` file.
