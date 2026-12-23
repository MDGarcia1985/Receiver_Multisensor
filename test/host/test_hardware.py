# File: test/host/test_hardware.py
# Purpose: Regression checks for pinned YSL hardware resolution.
# Contributors: Michael Garcia and Codex; contact: repository issue tracker.
# SPDX-License-Identifier: GPL-3.0-or-later
import importlib.util
import json
from pathlib import Path
import shutil
import tempfile
import unittest
ROOT = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location('generator',ROOT/'tools/generate_hardware.py')
generator = importlib.util.module_from_spec(spec)
spec.loader.exec_module(generator)

class HardwareTests(unittest.TestCase):
    """Purpose: Verify generated profile. Design: Independent mutation cases.
    Workflow: Host unittest. Data Handoff: assertion results."""
    def test_artifacts(self):
        """Purpose: Detect stale files. Design: Exact comparison.
        Workflow: Resolve pinned profile. Data Handoff: generated-byte assertion."""
        outputs = generator.resolve(ROOT)
        for p,text in outputs.items():
            self.assertEqual(text,(ROOT/p).read_text())
        self.assertIn('#define RADIO_DIO1 14',outputs['generated/hardware_config.h'])
        self.assertIn('UART1_RX_GPIO4',outputs['zephyr/app.overlay'])

    def test_reject_mutations(self):
        """Purpose: Reject collisions and tampering. Design: Isolated copy.
        Workflow: mutate manifest/snapshot. Data Handoff: explicit exceptions."""
        for mutation in ('same_pin','reserved','missing','digest'):
            with self.subTest(mutation=mutation), tempfile.TemporaryDirectory() as tmp:
                root = Path(tmp)
                shutil.copytree(ROOT/'hardware',root/'hardware')
                profile = root/'hardware/project.json'
                data = json.loads(profile.read_text())
                if mutation == 'digest':
                    source = next((root/'hardware/catalog').glob('*.json'))
                    source.write_text(source.read_text()+'\n')
                else:
                    data['connections']['sensor_TX'] = {'same_pin':'GPIO5','reserved':'GPIO9','missing':'GPIO999'}[mutation]
                    profile.write_text(json.dumps(data))
                with self.assertRaises((ValueError,KeyError)):
                    generator.resolve(root)

if __name__=='__main__':
    unittest.main()
