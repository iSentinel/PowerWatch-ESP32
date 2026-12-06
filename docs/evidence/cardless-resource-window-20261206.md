# Resource observation window

Prior CI 47693442502 passed 5/5 jobs on
bbb03f1e7ffb3b155ddc9311fa91a9caebba1719.
Gateway job job_01M96KB79X00E77HKAYN9NGEMG independently verified
artifact 16006640186 against the exact source revision and layout.
ZIP SHA256 e3619058820b4f69b1949912e1dfe20d2e9c00f80da814d916cc83f21a5e2faf.
App SHA256 11ac63f9fb54f22953fb35adf6cd48b1fbf93cbbb361f6a73ca0d3e6bb9320b8,
1089056 bytes, unsigned and unflashed.

The new host reviewer adds opt-in minimum valid observation span
and maximum inter-observation gap. Only distinct valid timestamps
contribute. Missing samples and repeated copies cannot fill gaps.
The CLI preserves the existing defaults and rejects invalid limits.
18 resource-log tests pass. No physical observations were collected.
