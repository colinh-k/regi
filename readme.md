# `regi`

## description

a c++ library to facilitate hardware register configuration and device communication

## compile and test this project with `cmake` presets

build and run tests on the host:
```bash
$ cmake --workflow apple-clang-debug
```
select the appropriate workflow for your host platform, or provide your own `cmake` toolchain file. if providing your own, see the `cmake` presets file for examples on how to add your own platform's workflow

> NOTE: currently, there are workflows configured for `clang` on macos, `gcc` on ubuntu, and `gnu arm-none-eabi` on macos and ubuntu

cross-compile the library using the `stm32f3` toolchain

> NOTE: for now, this cmake target probably doesnt compile anything

> TODO: i will eventually add a sample project to show the library compiles with a cross-compiler. necessary since the tests only compile on host machines

```bash
$ cmake --workflow stm32f3-debug
```

### cmake notes

- use `cmake --build <build-dir> -LAH` to list all the available `option()` settings. use `-LH` to omit `option()` settings marked as 'advanced'
- [this](https://discourse.cmake.org/t/looking-for-general-advice-on-using-toolchain-files/4596) is a forum post asking exactly the questions i have about cmake toolchain files. BUT IT REMAINS UNANSWERED !!!!

- TODO: summarize and document all the cmake build/configure options available, eg `"PROJECT_ENABLE_WARNINGS_AS_ERRORS": true` in the preset file

## troubleshooting library usage

- when using scoped enum type:
    - make sure to declare the enum's underlying type to be at MOST as big as the register's storage type. if you dont, you might see an error saying `concepts::compatible_storage_types` was not satisfied

## TODO
- [ ] add functionality to allow the user to specify if a register is read/write, readonly, writeonly, or restricted to some other special access pattern. this will allow users to catch errors at compile time (eg read of a write-only register)
- [ ] implement regi::write()
- [ ] provide a more ergonomic way to obtain a read_request/write_request object from a register block and a list of labels to read/write

- [ ] is there any way to model a bit range whos bits are spread across multiple registers ? eg bits 4-2 are in these bits of register A and bits 1-0 are in these other bits of register B

- [ ] should we allow the storage type of bit_range to be `bool` ? ultimately i want a way for a user to express that a single bit in a register is used as some boolean flag/indicator. an alterantive is using scoped enum types, which we already allow; potentially, regi could provide a set of standard enums, that provide ENABLED and DISABLED symbols
    - make sure to check that bool/enum bool types are only allowed for singular bit ranges

- [ ] add a concept which models a register_description and constrain the arguments to register_block. this helps the user only add register_description types to the block, and not bit_ranges (for example, which are easy to confuse)

- [ ] consider if a register_block_proxy should automatically convert to a single bit_range if it only contains a single bit range

- [ ] explore some test cases where we apply transform() to a returned std::expected. while writing some code with this library, i found that the parameter to the functor of transform() cannot be const nor a reference type
    - this is likely due to how the register_proxy object behaves, although i dont understand some parts of it.
    - basically, if we declare the param as `const auto &proxy`, then we cannot write `proxy["some_identifier_string"_i]` (using `regi` syntax). this is bc `operator[]` is not const.
    - however, idk why `auto &proxy` is also invalid (if we use `operator[]` on proxy). i would love to find out if declaring it without the reference impacts performance, since there might be a copy of proxy when constructing the parameter

- [ ] are there any guarantees about the order in which values are read or written ? eg does regi::write(A, B, C) guarantee that register A is written to before register B ? add some test cases to check the behavior.
    - pros (if guaranteed):
        - allows user to coalesce successive `write(A); write(B); write(C);` (which guarantees A before B before C) calls into a single `write(A, B, C);`
    - cons: 
    - pros (if not guaranteed):
        - forces users to use successive `write()` calls, which more clearly states the intent
    - it gets tricky if we have `write(AA, AB, B)` where `AA, AB` are part of the same register `A`, and `B` is a separate register. ideally, `write()` will perform a single write to register `A` with the contents of `AA, AB`. but what about the ordering of writes to `A` and `B` ?
        - i think the best solution would be to write the registers in the order in which any of their bit_ranges appears in the list. this would imply `A` is guaranteed to be written before `B`, in the example. same with `write(AB, AA, B)` and `write(AB, B, AA)` and `write(AA, B, AB)`. but for `write(B, AA, AB)`, `B` would be written before `A`

<!---->
<!-- #### for specifying a bit range's bits -->
<!-- gives the same structure: -->
<!-- Field<"label", {5_msb, 3_lsb}> -->
<!-- Field<"label", {3_lsb, 5_msb}> -->
<!---->
<!-- infers that the field is 1 bit wide at bit 3 -->
<!-- Field<"label", {3_lsb}> -->
<!-- Field<"label", {3_msb}> -->
<!---->
<!-- specify with bit and width format -->
<!-- Field<"label", {3_lsb, 2_w}> // 2 bits starting at bit 3 ie [4:3] inclusive -->
<!-- Field<"label", {3_msb, 2_w}> // 2 bits ending at bit 3, ie [3:2] inclusive -->
<!---->
<!-- and for all of the above examples, the order of arguments can be any, since -->
<!---->
<!-- maybe call it FieldAddress type ? or RangeAddress -->
<!---->
<!-- ##### implement access policy for fields -->
<!---->
<!-- maybe call it Device instead of RegisterGroup -->
<!---->
<!-- RegisterField -->
<!-- Register -->
<!-- RegisterGroup -->
<!---->
<!-- Field -->
<!-- Register -->
<!-- Group -->
<!---->
<!-- Range -->
<!-- Register -->
<!-- Device -->
<!---->
<!-- Range - group of contiguous bits in a single register -->
<!-- Register - group of Ranges all within a single register, and an address for that Register -->
<!-- Block - group of Registers accessible on the same bus -->
<!---->
<!-- labeled -->
<!---->
<!-- FieldAssignment (instead of write spec) -->
