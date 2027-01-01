package org.ivanvhs.bav;

import java.io.IOException;
import java.nio.charset.StandardCharsets;
import java.nio.file.Files;
import java.nio.file.Path;
import java.util.Arrays;
import java.util.List;
import java.util.Map;

public final class BavSelfTest {
    private BavSelfTest() {}

    public static void main(String[] args) throws Exception {
        testJavaAstFindingsAndFalsePositiveBoundaries();
        testMalformedJavaIsReportedAsPartiallyAnalyzed();
        testSecretRedactionAndReadOnlyBehavior();
        testFileCountLimit();
        testDirectoryCountLimit();
        System.out.println("BAV Java Guard self-test: PASS");
    }

    private static void testJavaAstFindingsAndFalsePositiveBoundaries() throws Exception {
        Path root = Files.createTempDirectory("bav-java-ast-test-");
        try {
            Path source = root.resolve("src/Probe.java");
            Files.createDirectories(source.getParent());
            String probe = """
                    import java.io.ObjectInputStream;
                    import java.security.MessageDigest;
                    import javax.crypto.Cipher;
                    import javax.net.ssl.SSLContext;
                    import javax.naming.InitialContext;
                    import javax.script.ScriptEngineManager;
                    final class Probe {
                        void run(ObjectInputStream input, InitialContext context, String value) throws Exception {
                            Runtime.getRuntime().exec(value);
                            input.readObject();
                            MessageDigest.getInstance("SHA-1");
                            Cipher.getInstance("DES/ECB/PKCS5Padding");
                            SSLContext.getInstance("TLSv1.1");
                            new ScriptEngineManager().getEngineByName("javascript").eval(value);
                            context.lookup(value);
                            Class.forName(value);
                            System.loadLibrary("untrusted");
                        }
                    }
                    """;
            Files.writeString(source, probe, StandardCharsets.UTF_8);

            Path safe = root.resolve("src/Safe.java");
            String safeSource = """
                    final class Safe {
                        String documentation = "Runtime.getRuntime().exec(command)";
                        // MessageDigest.getInstance("MD5");
                    }
                    """;
            Files.writeString(safe, safeSource, StandardCharsets.UTF_8);

            Map<String, Object> report = Bav.scan(root);
            @SuppressWarnings("unchecked")
            Map<String, Object> policy = (Map<String, Object>) report.get("policy");
            if (!Integer.valueOf(14).equals(policy.get("rules_total"))) {
                throw new AssertionError("Java Guard must publish the complete 14-rule policy count");
            }
            assertRule(report, "BAV-J-002");
            assertRule(report, "BAV-J-003");
            assertRule(report, "BAV-J-006");
            assertRule(report, "BAV-J-009");
            assertRule(report, "BAV-J-010");
            assertRule(report, "BAV-J-011");
            assertRule(report, "BAV-J-012");
            assertRule(report, "BAV-J-013");

            @SuppressWarnings("unchecked")
            List<Map<String, Object>> findings = (List<Map<String, Object>>) report.get("findings");
            boolean safePathFlagged = findings.stream().anyMatch(item ->
                    "src/Safe.java".equals(item.get("path"))
                            && ("BAV-J-002".equals(item.get("rule_id"))
                            || "BAV-J-006".equals(item.get("rule_id"))));
            if (safePathFlagged) {
                throw new AssertionError("comments and string literals must not trigger Java AST rules");
            }
            if (!"review".equals(report.get("verdict"))) {
                throw new AssertionError("Java source risks must produce a review verdict");
            }
        } finally {
            deleteTree(root);
        }
    }

    private static void testMalformedJavaIsReportedAsPartiallyAnalyzed() throws Exception {
        Path root = Files.createTempDirectory("bav-java-parse-test-");
        try {
            Files.writeString(root.resolve("Broken.java"),
                    "final class Broken { void run( { Runtime.getRuntime().exec(\"x\"); }",
                    StandardCharsets.UTF_8);
            Map<String, Object> report = Bav.scan(root);
            assertRule(report, "BAV-J-008");
        } finally {
            deleteTree(root);
        }
    }

    private static void testSecretRedactionAndReadOnlyBehavior() throws Exception {
        Path root = Files.createTempDirectory("bav-java-secret-test-");
        try {
            Path source = root.resolve("src/main/java/Probe.java");
            Files.createDirectories(source.getParent());
            String probe = """
                    import java.io.ObjectInputStream;
                    final class Probe {
                        Object unsafe(ObjectInputStream in) throws Exception { return in.readObject(); }
                    }
                    """;
            Files.writeString(source, probe, StandardCharsets.UTF_8);
            byte[] before = Files.readAllBytes(source);

            Path workflow = root.resolve(".github/workflows/ci.yml");
            Files.createDirectories(workflow.getParent());
            Files.writeString(workflow, "name: guarded\n", StandardCharsets.UTF_8);

            Map<String, Object> report = Bav.scan(root);
            if (!"review".equals(report.get("verdict"))) {
                throw new AssertionError("expected review verdict for deliberately unsafe fixture");
            }
            assertRule(report, "BAV-J-003");
            if (!Arrays.equals(before, Files.readAllBytes(source))) {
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
        } finally {
            deleteTree(root);
        }
    }

    private static void testFileCountLimit() throws Exception {
        Path root = Files.createTempDirectory("bav-java-limit-test-");
        try {
            for (int index = 0; index <= 5_000; index++) {
                Files.createFile(root.resolve(String.format("file-%05d.txt", index)));
            }
            try {
                Bav.scan(root);
                throw new AssertionError("workspace file-count limit must be enforced");
            } catch (IOException expected) {
                if (!expected.getMessage().contains("file-count limit")) {
                    throw expected;
                }
            }
        } finally {
            deleteTree(root);
        }
    }

    private static void testDirectoryCountLimit() throws Exception {
        Path root = Files.createTempDirectory("bav-java-directory-limit-test-");
        try {
            for (int index = 0; index <= 5_000; index++) {
                Files.createDirectory(root.resolve(String.format("directory-%05d", index)));
            }
            try {
                Bav.scan(root);
                throw new AssertionError("workspace directory-count limit must be enforced");
            } catch (IOException expected) {
                if (!expected.getMessage().contains("directory-count limit")) {
                    throw expected;
                }
            }
        } finally {
            deleteTree(root);
        }
    }

    private static void assertRule(Map<String, Object> report, String ruleId) {
        @SuppressWarnings("unchecked")
        List<Map<String, Object>> findings = (List<Map<String, Object>>) report.get("findings");
        boolean found = findings.stream().anyMatch(item -> ruleId.equals(item.get("rule_id")));
        if (!found) {
            throw new AssertionError("expected finding " + ruleId);
        }
    }

    private static void deleteTree(Path root) throws IOException {
        if (!Files.exists(root)) return;
        try (var walk = Files.walk(root)) {
            for (Path path : walk.sorted(java.util.Comparator.reverseOrder()).toList()) {
                Files.deleteIfExists(path);
            }
        }
    }
}
