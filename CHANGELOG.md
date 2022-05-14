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
 - Users can now define their own preference for ending systems and input their own boundary integrals for them by, e.g.,
		SetAMFOptions["EndingScheme" -> {"keyword1", "keyword2", ...}];
   see examples/user_defined_ending/run.wl for more details.
 - Users can now define Feynman prescription for each loop by, e.g.,
 		SetAMFOptions["Prescription" -> {1,-1, ...}];
   see examples/feynman_prescription/run.wl for more details.
 - Users can now compute epsilon-expansion of integrals with any D = D0-2eps using 'SolveIntegrals' after setting
 		SetAMFOptions["D0" -> D0];
   see examples/spacetime_dimension/run.wl for more details.
 - Users can now turn off the symmetries of external momenta when using "FiniteFlow+LiteRed" by 
 		SetReducerOptions["EMSymmetry" -> False];
 - Users can now evaluate integrals at complex kinematic points by 
 		SetReductionOptions["ComplexMode" -> True];
   see examples/complex_kinematics/run.wl for more details.