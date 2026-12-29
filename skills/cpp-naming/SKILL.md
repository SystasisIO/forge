---
name: cpp-naming
description: Name, document, format, or review C++ declarations in Forge-compatible code. Apply to modules, APIs, protocol types, and host models.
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

## Documentation and formatting

- Write declaration comments in English. Document public interfaces and their
  methods, public and protocol types and their fields, and persisted models
  and fields, including nested types and fields. Explain what each type
  represents, who owns or supplies its facts, and why its fields belong
  together.
- State the guarantees a caller needs. Where they matter, explain units and
  clocks, the meaning of absence or unset values, bounds and invariants,
  and failure or retry behavior. For operations, specify observable state
  changes, I/O, waiting and lifetime requirements when relevant. Explain
  what the declaration alone cannot tell the reader.
- Document each guarantee once, at the declaration a caller reads. A single
  comment may cover a specialization and its sole operation when they share
  one contract. Keep distinct overload preconditions next to each overload.
  In the implementation explain only additional decisions, such as why a
  second check is necessary after suspension or which update must roll back.
- Review private declarations, nested fields and parameters too. Explain
  who keeps borrowed data alive, which operations share a lock or transaction,
  and what remains valid on cancellation. Document the query an index serves,
  the meaning of a configuration default and the origin of a non-obvious limit.
  Include only facts relevant to the declaration.
- Omit narration of assignments, obvious locals, defaulted or deleted members
  and comments that merely repeat a name. Document special lifetime or cleanup
  requirements even on constructors and destructors. If a comment has to
  explain an ambiguous name or unrelated responsibilities, fix the name or
  ownership first. Keep development history in the change record.
- Use a short `//` comment immediately above a declaration for one concise
  explanation. Use a `/** ... */` block for longer documentation. Put both
  delimiters on their own lines. Align the opening delimiter with the
  declaration. Align the leading asterisks and the closing delimiter
  one column to the right. Do not use `///` or consecutive `//` lines for a
  single declaration. Use a block when a contract needs multiple sentences,
  separate conditions or more than one line.
- Indent by three spaces per level and use spaces for alignment.
  Hard tabs are forbidden. Keep lines within 120 columns, subject to the
  owning repository's documented exceptions. Group related declarations
  and fields. Separate distinct groups and the data, methods, indexes and
  metadata blocks with blank lines. Preserve declared and reflected field
  order in layout-only edits.
- Read the declaration with a real call site during review. Check that the
  comment correctly explains the owner, valid inputs, result, absence,
  failure and observable effects that matter to that caller.

```cpp
struct reservation {
   // Account responsible for this reservation.
   std::string owner;

   /**
    * Earliest Unix time at which renewal is allowed.
    *
    * An empty value means this reservation cannot be renewed.
    */
   std::optional<std::chrono::sys_seconds> renew_after;
};
```

## Review

1. Identify what one row, value or message represents and whose fact it is.
2. Check the name and documented guarantees at a real call site. Resolve
   ambiguity before approving the declaration.
3. Check public and serialized names separately. Keep table numbers, index
   keys, enum values and stored field order stable during internal renames.
4. Apply [create-db](../create-db/SKILL.md) for persisted storage semantics
   and index declarations. Automated checks verify spelling and form. A
   reviewer checks meaning and scope.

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
