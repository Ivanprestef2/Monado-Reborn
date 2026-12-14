"""Push-descriptor recording must go through the vkq queue, never the raw driver entry point.

Regression (GitHub #436, also #437/#438): the T228 per-object motion-vector pass
(mv_bind_vset in runtime/nvn/vulkan/obj_mv.inc) called the raw
g_vk.cmd_push_descriptor_set(cb, ...) on the producer thread while the vkq record
thread replayed the pass's other queued commands into the same VkCommandBuffer.
Two threads inside the NVIDIA driver on one command buffer faulted in nvoglv64
minutes into a session (write to a small/garbage address), on either thread.
Every other push in the tree already goes through q_vkCmdPushDescriptorSetKHR,
which queues in order when vkq is on and calls fn directly when it is off.
"""
import pathlib
import re
import unittest

ROOT = pathlib.Path(__file__).resolve().parents[2]
VK = ROOT / "runtime" / "nvn" / "vulkan"

# A direct recording call on a command buffer: the raw function pointer invoked
# with cb as its first argument (as opposed to passed to the q_ wrapper).
RAW_PUSH = re.compile(r"cmd_push_descriptor_set\(\s*cb\b")


def read(path):
    return (ROOT / path).read_text(encoding="utf-8")


class PushDescriptorVkqContract(unittest.TestCase):
    def test_no_raw_push_descriptor_recording(self):
        offenders = []
        for path in sorted(VK.glob("*.c")) + sorted(VK.glob("*.inc")):
            if path.name in ("vkq.c", "vkq.h"):
                continue
            for lineno, line in enumerate(path.read_text(encoding="utf-8").splitlines(), 1):
                if RAW_PUSH.search(line):
                    offenders.append(f"{path.relative_to(ROOT)}:{lineno}: {line.strip()}")
        self.assertEqual([], offenders)

    def test_obj_mv_push_is_queued(self):
        self.assertIn(
            "q_vkCmdPushDescriptorSetKHR(g_vk.cmd_push_descriptor_set, cb,",
            read("runtime/nvn/vulkan/obj_mv.inc"),
        )


if __name__ == "__main__":
    unittest.main()
