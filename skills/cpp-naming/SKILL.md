---
name: cpp-naming
description: Name or review C++ types, fields, functions, index tags and contracts in Forge-compatible code. Apply when introducing or changing names in modules, APIs, protocol messages or host models.
---

# C++ Naming

Use `lower_snake_case` for project-owned types, functions, fields, modules
and enum values. Preserve standard customization points, established Forge
conventions and public names. When reviewing, read the declaration alongside
one real call site. Identify the subject, operation, and observable guarantees.

## Entities and values

- Name a table for what one row represents, in the singular. Name each
  structure for one responsibility. A generic word such as `data`, `state`,
  `payload` or `public` needs a distinct meaning in its domain. If no name
  expresses what the fields have in common, examine the boundary first.
- Use the same term for the same fact through code and storage. Keep names
  short where the type and scope supply context. Distinguish roles such as
  `owner` and `issuer` when both are present. Avoid namespace repetition and
  type prefixes.
- Express IDs and times in their types. Use `model::id_t` for a local DB
  reference where its model can be imported. Distinguish a network or
  external ID from a local reference. Use `_id` for an identifier. Give
  numbers explicit units at a boundary where the type carries none.
- Distinguish a process phase, its outcome and the reason it is blocked.
  Use enum values such as `phase::pending`. Pick revision and sequence names
  according to the transition that changes the value.
- Name index tags for the lookup, such as `by_account`. The index declaration
  already identifies uniqueness. A new tag needs a query distinct from the
  existing ones.
- Name a message for its role in the operation. `command`, `ack`, `request`,
  `response` and `event` describe different contracts. Reuse the same type
  when meaning, ownership and compatibility coincide.

## Operations

- Make absence visible. Use `find_*` for a result that can be absent and
  `get_*` for a required result with an explicit failure contract. A predicate
  such as `contains` answers a question about existence. Keep an existing
  public operation with an established clear convention.
- Use verbs that expose changes and their subject. `insert`, `update`,
  `accept` and `erase` communicate different actions. A lookup that can
  create an entry names both effects. Qualify `wait`, `async_`, `some`, `all`
  or `try_` only when it changes the caller's expectations. Avoid `process`
  or `handle` when a more precise verb is available.
- Read predicates as questions. `has_` describes presence, `can_` describes
  permission or eligibility and `is_` describes identity or state. Use an
  unprefixed question such as `empty()` when it already reads clearly.

## Review

1. Identify what one row, value or message represents and whose fact it is.
2. At the call site, tell whether the operation can change state, wait or
   finish without a value. Resolve ambiguity before approving the name.
3. Check public and serialized names separately. Keep table numbers, index
   keys, enum values and stored field order stable during internal renames.
4. Apply [create-db](../create-db/SKILL.md) for table documentation and storage
   semantics. Comments explain intent and invariants. Automated checks can
   check spelling and form. A reviewer checks meaning and scope.

Sources for consistent spelling and explicit contracts are the
[C++ Core Guidelines naming rules](https://isocpp.github.io/CppCoreGuidelines/CppCoreGuidelines#S-naming),
[standard associative operations](https://eel.is/c++draft/associative.reqmts),
[Boost.Asio read guarantees](https://www.boost.org/doc/libs/latest/doc/html/boost_asio/reference/basic_stream_socket/async_read_some.html), and
[Boost.MultiIndex ordered indices](https://www.boost.org/doc/libs/latest/libs/multi_index/doc/reference/ord_indices.html).
BitShares illustrates focused object names and explicit read or write verbs.
TON illustrates separately named write and wait operations.
[BitShares objects](https://github.com/bitshares/bitshares-core/blob/3dd469e057f0fe9d24a3eae9a62cde1bc83844bc/libraries/chain/include/graphene/chain/account_object.hpp) ·
[BitShares DB operations](https://github.com/bitshares/bitshares-core/blob/3dd469e057f0fe9d24a3eae9a62cde1bc83844bc/libraries/chain/include/graphene/chain/database.hpp#L516) ·
[TON ValidatorManager](https://github.com/ton-blockchain/ton/blob/master/validator/interfaces/validator-manager.h#L312)
