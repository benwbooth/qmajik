#!/usr/bin/env python3
"""Tests for the repository-backed progress dashboard index."""

from __future__ import annotations

import json
import unittest

from tools.progress_dashboard import DashboardIndex, ROOT


class DashboardIndexTests(unittest.TestCase):
    @classmethod
    def setUpClass(cls) -> None:
        cls.index = DashboardIndex(ROOT)

    def test_summary_uses_real_binary_and_honest_metric_names(self) -> None:
        summary = self.index.summary()
        self.assertEqual(summary["binary"]["load_image_bytes"], 341_067)
        self.assertEqual(summary["metrics"]["game_functions"], 459)
        self.assertEqual(summary["metrics"]["explicitly_mapped_functions"], 1)
        self.assertEqual(summary["metrics"]["unmapped_functions"], 458)
        self.assertIn("citation_ported", summary["metrics"])
        self.assertGreater(summary["metrics"]["coverage_block_entries"], 0)
        self.assertEqual(len(summary["warnings"]), 3)

    def test_melee_function_links_assembly_coverage_and_rust(self) -> None:
        detail = self.index.function_detail(0x3506D)
        self.assertIsNotNone(detail)
        assert detail is not None
        self.assertEqual(detail["semantic_name"], "melee_hit_attempt")
        self.assertTrue(detail["assembly"])
        self.assertTrue(detail["coverage_hit"])
        self.assertTrue(detail["coverage_scenarios"])
        symbols = {mapping["symbol"] for mapping in detail["source_mappings"]}
        self.assertIn("resolve_melee_hit_attempt", symbols)
        self.assertTrue(
            any(mapping["path"] == "src/game/combat.rs" for mapping in detail["source_mappings"])
        )

    def test_function_filtering_can_find_dark_citation_gaps(self) -> None:
        rows = self.index.function_list(status="gap", coverage="dark")
        self.assertTrue(rows)
        self.assertTrue(all(row["citation_status"] == "gap" for row in rows))
        self.assertTrue(all(not row["coverage_hit"] for row in rows))

    def test_summary_and_detail_are_json_serializable(self) -> None:
        json.dumps(self.index.summary())
        json.dumps(self.index.function_detail(0x3506D))

    def test_address_map_covers_every_load_image_byte_exactly_once(self) -> None:
        assembly_map = self.index.assembly_map()
        sections = assembly_map["sections"]
        self.assertEqual(sections[0]["start"], 0)
        self.assertEqual(sections[-1]["end"], 341_067)
        self.assertEqual(sum(section["size"] for section in sections), 341_067)
        for left, right in zip(sections, sections[1:]):
            self.assertEqual(left["end"], right["start"])

    def test_address_map_clips_candidates_at_data_boundary(self) -> None:
        assembly_map = self.index.assembly_map()
        data = assembly_map["sections"][-1]
        self.assertEqual(data["kind"], "data")
        self.assertEqual(data["start"], 0x44000)
        self.assertEqual(data["end"], 0x5344B)
        self.assertEqual(data["coverage_conflicts"], [0x4AD6E])
        melee = next(
            section
            for section in assembly_map["sections"]
            if section.get("function_address") == 0x3506D
        )
        self.assertFalse(melee["rust_mapping_claim"])
        self.assertTrue(melee["rust_mapping_suggestion"])
        self.assertEqual(melee["name"], "melee_hit_attempt")

    def test_only_reviewed_manifest_records_count_as_mapped(self) -> None:
        direction = self.index.function_detail(0x04B4D)
        assert direction is not None
        mapping = direction["explicit_mapping"]
        self.assertIsNotNone(mapping)
        self.assertEqual(mapping["mapping_kind"], "decomposed")
        self.assertEqual(mapping["coverage"], "whole original function")
        self.assertEqual(
            {piece["symbol"] for piece in mapping["rust"]},
            {"Direction::from_delta", "sign", "Direction::keypad"},
        )
        self.assertTrue(all(piece["source"] for piece in mapping["rust"]))

        parley = self.index.function_detail(0x292D2)
        assert parley is not None
        self.assertIsNone(parley["explicit_mapping"])
        self.assertTrue(parley["source_mappings"])

    def test_static_call_graph_is_bidirectional_and_exposes_unknowns(self) -> None:
        summary = self.index.summary()["metrics"]
        self.assertGreater(summary["static_call_edges"], 0)
        graph = self.index.call_graph_for(0x3506D)
        self.assertEqual(graph["root"]["semantic_name"], "melee_hit_attempt")
        self.assertTrue(graph["callers"])
        self.assertTrue(graph["callees"])
        for callee in graph["callees"]:
            reverse = self.index.call_graph_for(callee["address"])
            self.assertIn(0x3506D, {node["address"] for node in reverse["callers"]})


if __name__ == "__main__":
    unittest.main()
