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
 - users can now input their own boundary integrals manually into the amflow systems by setting
 		SetAMFOptions["Ending" -> "Manual"];
   see examples/usr_defined_boundary/run.wl for more details