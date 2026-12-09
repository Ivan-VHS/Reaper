package org.ivanvhs.bav;

import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.List;
import java.util.Map;

public final class BavSelfTest {
    private BavSelfTest() {}

    public static void main(String[] args) throws Exception {
        Path root = Files.createTempDirectory("bav-java-self-test-");
        try {
            Path source = root.resolve("src/main/java/Probe.java");
            Files.createDirectories(source.getParent());
            String probe = """
                    import java.io.ObjectInputStream;
                    import java.security.MessageDigest;
                    final class Probe {
                        Object unsafe(ObjectInputStream in) throws Exception { return in.readObject(); }
                        byte[] weak(byte[] input) throws Exception { return MessageDigest.getInstance("MD5").digest(input); }
                    }
                    """;
            Files.writeString(source, probe, StandardCharsets.UTF_8);
            byte[] before = Files.readAllBytes(source);

            Path workflow = root.resolve(".github/workflows/ci.yml");
            Files.createDirectories(workflow.getParent());
            Files.writeString(workflow, "name: guarded\\n", StandardCharsets.UTF_8);

            Map<String, Object> report = Bav.scan(root);
            if (!"review".equals(report.get("verdict"))) {
                throw new AssertionError("expected review verdict for deliberately unsafe fixture");
            }
            @SuppressWarnings("unchecked")
            List<Map<String, Object>> findings = (List<Map<String, Object>>) report.get("findings");
            boolean deserialization = findings.stream().anyMatch(item -> "BAV-J-003".equals(item.get("rule_id")));
            boolean crypto = findings.stream().anyMatch(item -> "BAV-J-006".equals(item.get("rule_id")));
            if (!deserialization || !crypto) {
                throw new AssertionError("Java-specific rules were not detected");
            }
            @SuppressWarnings("unchecked")
            Map<String, Object> sensors = (Map<String, Object>) report.get("sensors");
            if (!"compound-eye.v1".equals(sensors.get("architecture"))
                    || ((Number) sensors.get("parallel_workers")).intValue() < 1
                    || ((Number) sensors.get("parallel_workers")).intValue() > 8
                    || ((Number) sensors.get("priority_control_plane_paths")).intValue() != 1
                    || !Boolean.TRUE.equals(sensors.get("deterministic_findings_order"))) {
                throw new AssertionError("bounded compound-eye sensor telemetry is incomplete");
            }
            String firstReport = Bav.toJson(report);
            String secondReport = Bav.toJson(Bav.scan(root));
            if (!firstReport.equals(secondReport)) {
                throw new AssertionError("same stable repository input did not produce deterministic output");
            }
            if (!java.util.Arrays.equals(before, Files.readAllBytes(source))) {
                throw new AssertionError("scanner modified an inspected source file");
            }

            Path credential = root.resolve("secrets.txt");
            String secret = "ghp_" + "A".repeat(30);
            Files.writeString(credential, "token = \"" + secret + "\"\n", StandardCharsets.UTF_8);
            Map<String, Object> secretReport = Bav.scan(root);
            String serialized = Bav.toJson(secretReport);
            if (serialized.contains(secret)) {
                throw new AssertionError("secret value leaked into report");
            }
            if (!"blocked".equals(secretReport.get("verdict"))) {
                throw new AssertionError("credential exposure must block");
            }

            Path oversized = root.resolve("docs/oversized.txt");
            Files.createDirectories(oversized.getParent());
            Files.write(oversized, new byte[(int) (2L * 1024L * 1024L + 1L)]);
            Map<String, Object> oversizedReport = Bav.scan(root);
            @SuppressWarnings("unchecked")
            List<Map<String, Object>> oversizedFindings =
                    (List<Map<String, Object>>) oversizedReport.get("findings");
            if (oversizedFindings.stream().noneMatch(item -> "BAV-J-009".equals(item.get("rule_id")))) {
                throw new AssertionError("oversized text input was not reported as incomplete");
            }

            Path outside = Files.createTempFile(root.getParent(), "bav-outside-", ".txt");
            String outsideSecret = "ghp_" + "B".repeat(30);
            Files.writeString(outside, "token = \\"" + outsideSecret + "\\"\\n", StandardCharsets.UTF_8);
            Path link = root.resolve("outside-link.txt");
            try {
                Files.createSymbolicLink(link, outside);
                Map<String, Object> linkReport = Bav.scan(root);
                String linkJson = Bav.toJson(linkReport);
                if (linkJson.contains(outsideSecret)) {
                    throw new AssertionError("scanner followed a symbolic link outside the repository");
                }
                @SuppressWarnings("unchecked")
                List<Map<String, Object>> linkFindings =
                        (List<Map<String, Object>>) linkReport.get("findings");
                if (linkFindings.stream().noneMatch(item -> "BAV-J-008".equals(item.get("rule_id")))) {
                    throw new AssertionError("symbolic-link boundary was not reported");
                }
            } catch (UnsupportedOperationException | SecurityException ignored) {
                // Some filesystems do not permit symbolic links to unprivileged test processes.
            } finally {
                Files.deleteIfExists(outside);
            }
            System.out.println("BAV Java Guard self-test: PASS");
        } finally {
            try (var walk = Files.walk(root)) {
                walk.sorted(java.util.Comparator.reverseOrder()).forEach(path -> {
                    try {
                        Files.deleteIfExists(path);
                    } catch (Exception error) {
                        throw new RuntimeException(error);
                    }
                });
            }
        }
    }
}
