# v1.0 Language Specification (Game-Scripting DSL)

This is Just the overall plan rn, might change as I make it :P

A dynamically typed, bytecode-compiled scripting language embedded in a C/`raylib` host. Designed for single-pass Pratt parsing, deterministic 60 FPS frame pacing via reference counting, and live hot-reloading.

---

## 1. Lexical Rules, Types & Memory Model

* **Comments:** `// single-line comment`
* **Statements:** Terminated with `;` and grouped with `{ ... }`.
* **Identifiers:** `[a-zA-Z_][a-zA-Z0-9_]*`
* **Unboxed Value Types (Stack/Inline — zero heap allocation, zero refcount overhead):**
  * `null` — absence of value
  * `bool` — `true`, `false`
  * `number` — IEEE-754 64-bit `double` (also used for host resource handles like sprite IDs)
  * `vec2` — built-in 2D vector (`vec2(x, y)` with `.x`, `.y`, native `+`, `-`, `*` scalar math, and direct component mutation like `bird.vel.y = -340;` or `bird.vel.y += 10;`)
* **Heap-Allocated Types (Deterministic Reference Counting):**
  * `string` — immutable, interned, null-terminated UTF-8 text (`"hello"`). Byte-indexed (`s[i]` returns an interned 1-byte `string`; `s[i] = ...` raises a runtime error).
  * `array` — dynamic, zero-indexed list (`[1, 2, 3]`, accessed via `arr[i]`)
  * `object` — flat, fixed-field entity record (`object Player { pos, vel, sprite }`), stored internally as a contiguous `Value[]` array with no per-instance hash table
* **Memory Policy:** Immediate deallocation when `ref_count` hits zero (no stop-the-world GC pauses). Circular references are not collected in v1.0 and must be broken explicitly with `null`.

---

## 2. Core Syntax & Grammar

```ebnf
program     := declaration* EOF ;
declaration := objectDecl | fnDecl | varDecl | statement ;

objectDecl  := "object" IDENT "{" IDENT ("," IDENT)* "}" ;
fnDecl      := "fn" IDENT "(" params? ")" block ;
varDecl     := "let" IDENT ("=" expr)? ";" ;

statement   := exprStmt | ifStmt | whileStmt | forStmt | returnStmt | breakStmt | block ;
ifStmt      := "if" "(" expr ")" block ("else" block)? ;
whileStmt   := "while" "(" expr ")" block ;
forStmt     := "for" "(" IDENT "in" expr (".." expr)? ")" block ;
returnStmt  := "return" expr? ";" ;
breakStmt   := "break" ";" ;
block       := "{" declaration* "}" ;
```

### Operator Precedence (Pratt Table, Lowest to Highest)

```text
1. Assignment   :  =   +=   -=   *=   /=
2. Logical OR   :  or
3. Logical AND  :  and
4. Equality     :  ==   !=
5. Comparison   :  <   <=   >   >=
6. Term         :  +   -
7. Factor       :  *   /   %
8. Unary        :  !   -   ++   --
9. Postfix      :  call()   index[]   field.name   ++   --
```

### Operator Semantics
* **Strict `+`:** Only `number + number`, `vec2 + vec2`, and `string + string` are valid. Mixing types (e.g., `"Score: " + 10`) raises a runtime type error—use `fmt()` or `str()` instead.
* **Compound Assignments (`+=`, `-=`, `*=`, `/=`):** Valid on assignable targets (locals, globals, `object` fields, and `vec2` components).
* **`++` and `--`:** Valid on assignable targets only. Prefix evaluates to the new value; postfix evaluates to the old value.
* **`for-in` Loops:** `for (x in arr)` iterates over an `array` using hidden stack locals (`$seq`, `$idx`); `for (i in a..b)` iterates over the half-open numeric range `[a, b)` with zero heap allocations.

---

## 3. Host Contract (`raylib` Lifecycle & Native FFI)

The C host owns the window and main loop. On initial load (and on hot-reload), it compiles the script, runs top-level declarations, and caches `ObjFunction*` pointers to three optional global hooks so per-frame dispatch avoids hash-table lookups:

* **`fn init()`** — runs once at startup (skipped on soft hot-reload to preserve live entity state).
* **`fn update(dt)`** — runs every frame; `dt` is delta time in seconds (`GetFrameTime()`).
* **`fn draw()`** — runs every frame inside `BeginDrawing()` / `EndDrawing()`.

Entities are **script-owned** (`object` instances on the VM heap); GPU textures are **host-owned** in a deduplicated C asset table and passed to scripts as integer handles (`0, 1, 2, ...`, or `-1` on failure).

### Minimal Native FFI Surface (Bound in C)

| Category | Native Functions |
| :--- | :--- |
| **Rendering & Sprites** | `clear(r, g, b)`, `draw_rect(x, y, w, h, r, g, b)`, `draw_circle(x, y, rad, r, g, b)`, `draw_text(str, x, y, size, r, g, b)`, `load_sprite(path)`, `draw_sprite(id, x, y)` |
| **Input & Window** | `key_down(code)`, `key_pressed(code)`, `screen_w()`, `screen_h()` |
| **Arrays, Strings & I/O** | `len(x)` *(array or string)*, `push(arr, val [, idx])`, `pop(arr [, idx])`, `str(val)`, `fmt(template, ...)` *(replaces `{}` placeholders)*, `print(...)` *(variadic, space-separated)* |
| **Math** | `random()`, `sin(x)`, `cos(x)`, `sqrt(x)` |

---

## 4. Reference Script (v1.0 Target & 60 FPS Benchmark)

```c
object Ball { pos, vel, rad }

let balls = [];
let N = 1000;
let bounces = 0;

fn init() {
    for (i in 0..N) {
        let p = vec2(random() * screen_w(), random() * screen_h());
        let v = vec2((random() - 0.5) * 200, (random() - 0.5) * 200);
        push(balls, Ball(p, v, 4));
    }
}

fn update(dt) {
    let w = screen_w();
    let h = screen_h();
    for (b in balls) {
        b.pos += b.vel * dt;
        if (b.pos.x < 0 or b.pos.x > w) { b.vel.x = -b.vel.x; bounces++; }
        if (b.pos.y < 0 or b.pos.y > h) { b.vel.y = -b.vel.y; bounces++; }
    }
}

fn draw() {
    clear(18, 18, 24);
    for (b in balls) {
        draw_circle(b.pos.x, b.pos.y, b.rad, 240, 100, 80);
    }
    draw_text(fmt("Balls: {} | Bounces: {}", len(balls), bounces), 12, 12, 20, 220, 220, 220);
}
```

---

## 5. Explicitly NOT Building in v1.0 (Scope Fence)

* **No classes, methods, or inheritance** — flat `object` records + standalone functions only.
* **No closures or upvalues** — top-level functions and lexical block locals only.
* **No tracing GC or cycle collector** — pure reference counting; break cycles manually with `null`.
* **No generic iterator protocol** — `for-in` supports `array` and `a..b` numeric ranges only.
* **No implicit `+` string coercion or string interpolation** — use `fmt()` or `str()`.
* **No modules or `import` system** — single-file scripts with hot-reload.
* **No exceptions / `try-catch`** — runtime errors print line number + stack trace and halt cleanly.
* **No bitwise operators or `%=`.**