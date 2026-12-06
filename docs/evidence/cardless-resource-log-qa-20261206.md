# Cardless resource-log review evidence

CI run 47688943270 passed five jobs on commit
4a181da72ffa992d0657ffc69264c0106b7d1040.
Gateway job job_01M96CX27400XPRF563ZJC15X2 independently downloaded
artifact 16004485763 and verified the exact commit, checksum
manifest and flash layout. ZIP SHA256:
5cdf1023ef55801022651aaf50571c893a4e7e48a32e642d356a510dfe2840a1.
Application SHA256:
87ad391c1cf0860546aeae5f9e73e0e9f5f1bb0b73d67e96527b86538902d0d3.
Application size 1089056 bytes. Unsigned, not flashed.

The following commit b8ad9d9ecb1327f6af1754ff08db3ae531dbae21
adds rejection of conflicting payloads at equal timestamps in
the resource stream and each separate worker stream. Identical
duplicate observations are descriptive only; they cannot increase
distinct worker coverage. Interleaved different workers may share
timestamps. Conflicts are counted as malformed, not used for minima.
Fourteen host resource-log tests pass. Physical resource, serial
and stack acceptance remains NOT RUN. The preceding verified
firmware belongs to the preceding commit, not this new revision.

The initial push returned a GitHub internal server error, but
the exact remote branch head was subsequently verified and cloned.
No forced push or source substitution was performed.
