v1.0
====
 - release


changes since v1.0
==================

bug fixes:
 - fix a bug of kira interface, which might result in failure of numerical reduction

optimizations & new features:
 - optimize the structure of temporary files
 - the function 'SolveIntegrals' can now output vanishing target integrals
 - users can now define their own preference for ending systems and input their own boundary integrals for these ending systems
 		SetAMFOptions["EndingScheme" -> {"keyword1", "keyword2", ...}];
   see examples/usr_defined_ending/run.wl for more details