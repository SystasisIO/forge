module;

export module forge.chain.savanna.admission;

export import forge.chain.savanna.candidate;
export import forge.chain.savanna.extensions;

export namespace forge::chain::savanna {

struct genesis_candidate {
   forge::chain::protocol::signed_block block;
   candidate value;
};

// Controls when fork admission compares the header's finality Merkle root.
enum class finality_root_check {
   // Compare the root unless the claimed block is ahead of the parent's executed validation.
   when_available,

   // Defer comparison of a non-genesis root until strict admission, even if it is currently available.
   defer,
};

// Header and block data prepared for the independent Merkle, signature and QC checks.
struct prepared_admission {
   // Canonical block ID computed from the header.
   block_id id;
   // Decoded block extensions, including any quorum certificate.
   block_extensions block;
   // Decoded header extensions, including the quorum claim.
   header_extensions header;
   // Signing authority selected from the parent for the block's slot.
   forge::chain::protocol::producer_authority producer;
   // Expected header action root. Used only when requires_execution is false.
   digest expected_action_root;
   // The finality root must be compared by strict admission before applying the candidate.
   bool requires_execution = false;
};

[[nodiscard]] genesis_candidate make_genesis_candidate(const genesis& value, state_commitment commitment);
// Prepare strict admission, requiring the expected finality root from the supplied parent's validation.
[[nodiscard]] prepared_admission prepare(const candidate& parent, const forge::chain::protocol::signed_block& block);

/**
 * Prepare a block for the fork graph. Run verify_merkle, verify_signature and verify_qc before finishing it.
 *
 * Deferral requires a nonzero claimed root and an executed validation range that can reach the claim.
 * When requires_execution is true, repeat strict admission from the executed parent before applying the block.
 */
[[nodiscard]] prepared_admission prepare_candidate(
    const candidate& parent, const forge::chain::protocol::signed_block& block,
    finality_root_check check = finality_root_check::when_available);

// Check the transaction Merkle root and compare the finality root unless its comparison was deferred.
void verify_merkle(const forge::chain::protocol::signed_block& block, const prepared_admission& prepared);
void verify_signature(const forge::chain::protocol::signed_block& block, const prepared_admission& prepared);
void verify_qc(const candidate& parent, const prepared_admission& prepared);
[[nodiscard]] candidate finish(const candidate& parent, const forge::chain::protocol::signed_block& block,
                               prepared_admission prepared);
[[nodiscard]] candidate admit(const candidate& parent, const forge::chain::protocol::signed_block& block);

} // namespace forge::chain::savanna
