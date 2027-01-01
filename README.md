# OperationArchitecture
An architecture that is based on individual operations to create configurable systems<br/>

## Programs

`Program<&interpreter>` validates an ordered sequence of up to 16 roots
with no unbound inputs or outputs. Pass a nonzero two-bit phase selection
per root to `Load`, starting at the low end of the mask. The host calls
`Execute(ProgramType::Startup)` once, then `Execute(ProgramType::Loop)`
per iteration. Both phases can select the same root. The interpreter
initializes that root once and both calls use the same state. Call `Clear`
before replacing the underlying instruction data.

## Instruction data

`header.Data<T>(byteOffset)` advances past the instruction header,
adds the optional byte offset and rounds the address up to `alignof(T)`. `header.End<T>()` points
past the entire instruction, including any final word padding. Both default
to byte pointers. Check the layout, bounds and alignment before reading a
typed value.

For data following a fixed configuration, use `Data<T>(&config)`.
For example, both table types use `Data<float>(this)` to find
the first axis. Align the beginning of the tune for the most strictly
aligned type it contains. The encoder must include the full tune header
and any enclosing instructions when aligning fields.

## Configuration and state

Declare `const MyConfig &_config;` as the first public data member of
a configured aggregate. The binding infers `Binding::Config<Op>` from
this reference and constructs the operation with `Op{config}`. If the
operation has private state, provide a constructor that initializes
`_config` from `const MyConfig &`. A custom factory can also supply
resources at construction. The tune must stay alive and unchanged
until the interpreter is cleared.

The reference occupies one pointer on the supported targets. If
`sizeof(Op) > sizeof(const MyConfig *)`, the interpreter keeps the
instance between calls. Padding from extra alignment also counts toward
this size. For operations without `_config`, the binding uses
`std::is_empty_v<Op>`. A custom `Create` factory always gets a persistent
instance.

## Validation

The configuration and the operation can each define a `Validate` method.
Both are optional for ordinary fixed-size payloads.

### Before construction

Put field, layout and child checks on the config. This pass runs without
access to hardware services or runtime state. The binding checks that the
fixed prefix fits before reading it.

- Use `bool Validate() const` for fixed-size fields. The binding checks the
  exact size including word padding, even if there is no validator.
- Use `bool Validate(size_t size) const` for trailing data such as table axes.
  `size` counts payload bytes, including the fixed configuration, any embedded
  instructions and final padding. It excludes the enclosing instruction header.
  Check counts before computing offsets.
- For embedded instructions, put the interpreter template parameter on
  the config struct. Its `Validate(size_t size)` checks each child in
  storage order and verifies that the children fill the expected space.

Group stores a 32-bit count followed by that many complete instructions.
Each nested group counts as one child. `Validate(size)` checks
that the children fill the payload exactly. An empty group has a zero
count and no following instructions.

Condition uses its single child's instruction header as the fixed config.
Validation checks that the child fills the payload. The operation calls
`_config.Child()` to access it.

Package stores a 32-bit count, one 32-bit variable ID per slot, then
the child instruction. The count includes zero IDs for forwarded slots.
The config validates the count and child bounds before the operation
checks IDs against the variable map.

For example, this config expects one embedded output with one input and
no return values.

```cpp
template<const Interpreter *Owner>
struct PulseConfig
{
    float Duration;

    Operation<Owner> Output() const { return {Data<Instruction>(this)}; }

    bool Validate(size_t size) const
    {
        const auto output = Output();
        return Duration >= 0 && output.Validate({0, 1}) &&
               sizeof(*this) + output.Address->Size() == size;
    }
};
```

Declare `const PulseConfig<Owner> &_config;` in `Pulse<Owner>`.
Register it with `Bind<Pulse<&interpreter>>(id)` and load that registry
with the same interpreter. Each interpreter gets a distinct config type
with the same binary layout. The interpreter pointer takes no tune space.

### After construction

Define `bool Validate() const` on the operation to inspect constructed
state or query dependencies. All persistent instances exist at this point.
Stateless operations receive a temporary bound to their config. For
example, the recorder checks its allocated frames and verifies that its
period fits the timer. Reserve hardware setup, callbacks and scheduling for
`Initialize()`. Each parent initializes its own children.

## Operation signatures

The binding infers a fixed signature from the types in `Execute`. A raw
operation with a fixed interface can declare a static `Signature`. When the
interface depends on the configuration, calculate it in a separate method
on the operation. Signature queries run on temporary operations before
persistent construction. Only read the tune in this method. For example,
a CAN pack operation returns one value and takes one input per field.

```cpp
OperationArchitecture::OperationSignature OperationSignature() const
{
    return {1, _config.Count};
}
```

A group merges the signatures of its members. Incompatible input and output positions produce an invalid
signature and prevent loading.

`op.OperationSignature()` reads the signature without advancing the load
cursor or repeating validation. It returns an invalid signature for a null
address, an unvalidated instruction or a cleared tune. The low-level
`entry.OperationSignature(header)` callback assumes that the caller has
already validated the configuration.

## Load order

1. The loader binds the variables and allocates the dispatch table and
   instruction bitmap. It validates each config once, checks the
   expected signatures and marks each validated address in the bitmap.
2. The loader uses the bitmap to construct persistent operations in storage
   order. It records each new instance immediately so a failed allocation
   can release everything constructed so far.
3. The loader walks the marked addresses again and calls each operation's
   runtime validator once. A failure destroys all constructed instances
   before any initializer runs.
4. The loader initializes the roots. Each parent
   initializes its embedded operations once in storage order. Hardware setup
   belongs in `Initialize()`.

During configuration validation call `op.Validate()` once per embedded operation. Use
`op.Validate(expected)` when the parent requires a particular signature.
Both functions return false outside the config pass. After a successful load,
`op.Initialize()` succeeds without repeating setup.

With board storage, the arena allocates directly from the supplied buffer.
On exhaustion, the loader destroys the constructed instances, clears the
variable map, resets the arena and returns false. The buffer is reusable,
but its previous contents are not preserved. Without board storage, the
arena allocates stable blocks on demand. In both modes `StateBytes()`
reports the bytes required in an aligned fixed buffer, excluding heap
bookkeeping.
