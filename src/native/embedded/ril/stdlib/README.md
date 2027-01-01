# RIL standard-library boundary

RIL v0.1 intentionally has no hidden runtime, allocator, garbage collector, or thread scheduler. Its initial standard-library boundary is the platform C ABI: declare an external function and call it using its declared scalar or pointer signature.

The first release supports integer scalar parameters/results, `ptr`, and external function calls. A stable, platform-neutral system API will be added only after the core ABI and ownership model are frozen.
