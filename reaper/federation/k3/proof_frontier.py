"""Compatibility imports for the historical proof-frontier module.

New code should import from :mod:`kaskad_k3.review_frontier`. The retained
names do not create or certify mathematical proofs.
"""

from .review_frontier import build_proof_frontier, build_review_frontier

__all__ = ["build_review_frontier", "build_proof_frontier"]
