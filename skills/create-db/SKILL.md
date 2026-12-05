---
name: create-db
description: Create, change, format, or review host-side forge.db.object models and index declarations, with explicit BitShares-style template blocks. Extends create-library; does not govern Contract SDK guest multi_index tables.
---

# Skill: DB Object Models And Indexes

Apply [create-library](../create-library/SKILL.md) first for file ownership,
module/source pairing and declaration-before-metadata placement. This skill
adds the host-side `forge.db.object` declaration style; Contract SDK guest
`multi_index` tables use [create-contract-library](../create-contract-library/SKILL.md). For names of models, fields, index tags and methods, apply
[cpp-naming](../cpp-naming/SKILL.md).

Read the current [DB Object README](../../libraries/db/object/README.md) for
the descriptor, registration, transaction and ranked-schema contracts. Use
existing `object_index`, `indexed_by`, `primary_unique`, `ordered_*`, `ranked_*`,
`member`, `const_mem_fun` and `composite_key` templates; do not create wrappers
or a second indexing mechanism.

## Justify Persistent State Before Adding It

Before introducing a table, stored field or index, record a short design note
with four items:

1. The concrete scenario and its requirement, with a source or a reproducible case.
2. The owner and the operations that write and read it.
3. Why an existing record, a typed reference or a calculation cannot cover the
   scenario. For an index, name the query and measure representative data when
   the tradeoff is uncertain.
4. Its lifetime, cleanup rule and the behavior of an older store at startup.

Review the note before implementation. Current call sites and passing tests can
verify a proposed design, but do not establish the need for stored state. Keep
failure handling tied to agreed requirements and reproducible scenarios.

## Require A Minimal Model At Acceptance

- Compact storage and a direct end-to-end flow are acceptance requirements
  for schema refactoring. Ask a reviewer who did not author the change to
  derive the smallest model from the agreed scenarios before presenting the
  implementation. Compare that model with the actual reads and writes on
  every participating node. Simplify any difference that no agreed scenario
  or measured limit requires.
- Give every durable fact one owner. Derive a value from that owner where
  possible. Keep a projection for an index only with a named query, a
  measured comparison with the simpler query, and an atomic consistency
  rule. Retain protocol fields only where their exact value cannot be
  reconstructed from the durable owners at the time of use.
- Store each ownership link once. The child keeps its owner's typed record ID.
  Read the children through that reference or an existing index. A pointer
  from the owner is a separate fact only if it selects one specific child
  among several valid ones. Name the selection and show a case where querying
  the children cannot reconstruct it after restart.
- Prefer `model::id_t` for local references and keep the type number with its
  model. A lightweight ID declaration belongs beside its owner when importing
  the complete model creates a dependency cycle. Use the protocol identity at
  the network boundary.
- Check the supported range, sign and serialized size of counters, enum values
  and bit sets, including index keys. Choose the width from the domain and
  verify old format handling.
- Record the persisted shape before and after, including nested fields,
  measured row, data and index sizes under the same load before and after
  normal cleanup, and the cost of reads affected by the tradeoff. Count
  referenced blobs with their owners. Resolve the review before acceptance,
  and report any acceptance check that could not be completed.

## Persisted States And Flags

- Represent mutually exclusive states with an `enum class` that has an explicit
  underlying type. Put independent boolean properties of the same record in
  one zero-initialized `flags` field with named bit masks.
- Use `std::uint8_t` for up to eight persisted flags or `std::uint16_t` when
  more than eight are needed. Preserve the bit assignments as part of the row
  format. Check the schema version when converting existing boolean fields.
- Expose domain-named boolean methods for reading flags and use `const_mem_fun`
  for queries that index a flag. Reflect the stored `flags` field once.

The flag representation follows [BitShares asset options](https://github.com/bitshares/bitshares-core/blob/d82779932a5d866239659bcbcf07f4ba02729d1c/libraries/protocol/include/graphene/protocol/asset_ops.hpp#L63).

## Persisted Time And Duration

- Declare timestamps and intervals as time-point and duration types. Use
  `std::chrono::sys_seconds` for a local Unix timestamp in seconds or an
  existing Forge type with matching semantics. Use duration types for
  age, timeout and retention intervals.
- State the persisted epoch, unit and supported range. Reuse the matching
  codec and explicitly project the sortable scalar for ordered indexes.
  Keep raw integers at encoding and configuration boundaries.
- Check older row bytes and index keys when changing the type or unit. Advance
  the schema marker if the persisted representation changes.

## Declaration Layout

- Indent by 3 spaces and keep lines within 120 columns.
- Describe each model and nested stored struct in English. Explain what
  fact the type owns and why its data belongs together. A type with several
  responsibilities worth explaining may need a short documentation block.
- Document every persisted field in English, including nested fields. Keep
  simple explanations short. Use a longer comment when the source, unit,
  meaning of absence or invariant matters to correct use.
- Read the declaration as a whole. Use blank lines at changes of subject
  and between data, methods, indexes and serialization. Keep closely
  related fields together. Preserve reflected order for layout-only edits.
- Declare the model before its index descriptor. Put the object type argument
  and `indexed_by<...>` on separate lines beneath `object_index<`.
- Keep a simple index on one line when it fits, including its short leaf
  extractor. Split a complex `composite_*` index into its own block. Its tag
  may share the `ordered_*<` or `ranked_*<` line when that line fits; start the
  composite block on the next line and give each key component its own line.
- Break a long variadic `member<...>` into one member-pointer step per line.
  Preserve the extraction path visibly instead of introducing an alias.
- Close each complex template level on a separate line at its opening
  indentation. A short leaf such as `member<&item::name>>` may keep `>>`;
  never collapse several complex levels into a closing tail such as `>>>>;`.
- Keep existing comparator, `ranked_schema<...>` and other extra arguments
  after the composite block, at the enclosing index's argument indentation.
  Follow the actual Forge template signature; donor comparator APIs do not
  become Forge APIs through this style rule.
- Do not add `typedef`, `using namespace`, namespace aliases or extractor
  aliases to shorten declarations. The natural `using item_index = ...`
  descriptor declaration is expected.
- Put reflection macros, `FORGE_DB_OBJECT(...)` and schema specializations in
  the final metadata block with their required namespace/export placement.

Clang-format 22 with the current repository configuration collapses this
layout. Preserve these template blocks manually after formatting. Do not add
scattered `clang-format off` regions or change the global formatter for DB
declarations.

## Example

Fragment of an owning module that imports `forge.db.object.object` and
`forge.db.object.index`, with the normal standard headers, Boost.Describe and
`forge/db/object/macros.hpp` available:

```cpp
export namespace forge::example {

// Measurements of the same retained payload.
struct payload_stats {
   // Length in bytes before storage encoding.
   std::uint64_t bytes = 0;
};

// Retained content metadata used without loading the content itself.
struct payload {
   // Measurements obtained before publishing the retained content.
   payload_stats stats;
};

// Retained payload metadata indexed by name and group.
struct item : forge::db::object::object<item, 1, 7> {
   // Stable name used for exact lookup.
   std::string name;
   // Group used to browse and count related items.
   std::uint32_t group = 0;
   // Metadata used to index the payload by size.
   payload content;

   constexpr std::uint64_t size() const noexcept
   {
      return content.stats.bytes;
   }
};

struct by_id;
struct by_name;
struct by_group_size;
struct by_group_bytes;

using item_index = forge::db::object::object_index<
   item,
   forge::db::object::indexed_by<
      forge::db::object::primary_unique<by_id>,
      forge::db::object::ordered_unique<by_name, forge::db::object::member<&item::name>>,
      forge::db::object::ordered_non_unique<by_group_size,
         forge::db::object::composite_key<
            forge::db::object::member<&item::group>,
            forge::db::object::descending<
               forge::db::object::const_mem_fun<&item::size>
            >
         >
      >,
      forge::db::object::ranked_non_unique<by_group_bytes,
         forge::db::object::composite_key<
            forge::db::object::member<&item::group>,
            forge::db::object::member<
               &item::content,
               &payload::stats,
               &payload_stats::bytes
            >
         >,
         forge::db::object::ranked_schema<1>
      >
   >
>;

BOOST_DESCRIBE_STRUCT(payload_stats, (), (bytes))
BOOST_DESCRIBE_STRUCT(payload, (), (stats))
BOOST_DESCRIBE_STRUCT(item, (forge::db::object::object<item, 1, 7>), (name, group, content))

}

FORGE_DB_OBJECT(forge::example::item_index)
```

## Semantic And Validation Boundary

Formatting preserves descriptor and key order, uniqueness, extractor types
and paths, object IDs, schema versions, rank/sum definitions, comparators and
transaction behavior. For an intentional persisted-schema change, follow the
README's explicit migration/rebuild contract; do not disguise it as formatting.
Models remain backend-neutral declarations; runtime registration and mutations
use the existing store and transaction APIs.

For formatting-only edits, verify C++ token equivalence before and after,
allowing whitespace changes and equivalent `>>`/`> >` template closings, and
inspect the resulting blocks and metadata placement. Use compiler tokens or a
C++ lexer; stripping all whitespace is not sufficient because it can hide
changes inside literals. A full runtime build is not required solely for
whitespace. For semantic changes, run the owning model/index checks and
relevant DB tests.

The formatting donor is BitShares Core at
`7e4595b3b823bf68ede2e3ab8b76b0005c78f72a`:
[account indexes](https://github.com/bitshares/bitshares-core/blob/7e4595b3b823bf68ede2e3ab8b76b0005c78f72a/libraries/chain/include/graphene/chain/account_object.hpp#L375-L390)
and [market indexes](https://github.com/bitshares/bitshares-core/blob/7e4595b3b823bf68ede2e3ab8b76b0005c78f72a/libraries/chain/include/graphene/chain/market_object.hpp#L79-L121).
This adopts declaration readability, not Graphene backend semantics. Broader
mechanism provenance remains in the
[ObjectDB donor baseline](../../docs/donors/forge-objectdb-donor-baseline-v1.md)
and [ranked-index donor note](../../docs/donors/forge-db-object-aggregates-v1.md).
