v1.0
====
 - Released.


Changes since v1.0
==================

Bug fixes
---------
 - Fixed a bug of kira interface, which might result in failure of numerical reduction.

Optimizations and new features
------------------------------
 - Optimized the structure of temporary files.
 - Optimized the generation of boundary integrals.
 - The function 'SolveIntegrals' can now output vanishing target integrals.
 - Users can now define their own preference for ending systems and input their own boundary integrals for them by
		SetAMFOptions["EndingScheme" -> {"keyword1", "keyword2", ...}];
   see examples/usr_defined_ending/run.wl for more details.