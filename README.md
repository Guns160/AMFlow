AMFlow
======

This is a proof-of-concept implementation of the auxiliary mass flow method. 

Auxiliary mass flow is a method for numerically evaluating Feynman integrals and phase-space integrations with arbitrary precision in dimensional regularization scheme. By introducing an auxiliary mass parameter to the original integral family, all integrals in this family become combinations of much simpler integrals when the auxiliary parameter approaches the infinity. Then original Feynman integrals are obtained through the analytical continuation from the infinity to 0, which can be realized using numerical differential equation techniques.

It is based on the following publications:
- Xiao Liu, Yan-Qing Ma and Chen-Yu Wang. A systematic and efficient method to compute multi-loop master integrals. [Phys. Lett. B 779 (2018) 353-357][arXiv: 1711.09572]
- Xiao Liu, Yan-Qing Ma, Wei Tao and Peng Zhang. Calculation of Feynman loop integration and phase-space integration via auxiliary mass flow. [Chin. Phys. C 44 (2020) 1, 013115][arXiv: 2009.07987]
- Xiao Liu and Yan-Qing Ma. Multiloop corrections for collider processes using auxiliary mass flow. [Phys. Rev. D 105 (2022) 5, L051503][arXiv: 2107.01864]
- Xiao Liu and Yan-Qing Ma. AMFlow: a Mathematica package for Feynman integrals computation via Auxiliary Mass Flow. [arXiv: 2201.11669]
- Zhi-Feng Liu and Yan-Qing Ma. Automatic computation of Feynman integrals containing linear propagators via auxiliary mass flow. [Phys. Rev. D 105 (2022) 7, 074003][arXiv: 2201.11636]
- Zhi-Feng Liu and Yan-Qing Ma. Feynman integrals are completely determined by linear algebra. [arXiv: 2201.11637]

As a by product, this tool also provides a solver [diffeq_solver/DESolver.m] for ordinary differential equations.


Dependencies
============

In general, this tool depends on external programs to do integral reductions. Currently only interfaces to FiniteFlow+LiteRed and Kira are provided. But interface to any other program can be added freely by users according to their own requirements. (If you just want to use the differential equations solver in this tool, then no external package is needed.)

#### FiniteFlow+LiteRed

If you prefer to use FiniteFlow+LiteRed as a reducer, you should first install the following packages:
- FiniteFlow (https://github.com/peraro/finiteflow/);
- LiteIBP.m (https://github.com/peraro/finiteflow-mathtools/);
- LiteRed v1.83 or later (https://www.inp.nsk.su/~lee/programs/LiteRed/).

Then reset variables in ibp_interface/FiniteFlow/install.m:
- $FFPath, as path to [FiniteFlow.m], e.g., "/home/abc/finiteflow-master/mathlink";
- $FFLibraryPath, as path to [fflowmlink.so], e.g., "/home/abc/finiteflow-master";
- $LiteIBPPath, as path to [LiteIBP.m], e.g., "/home/abc/finiteflow-mathtools-master/packages";
- $LiteRedPath, as path to [LiteRed.m], e.g., "/home/abc/LiteRed".

#### Kira

If you prefer to use Kira as a reducer, you should first install:
- Kira v2.2 or later (https://kira.hepforge.org/);
- Fermat (http://home.bway.net/lewis/).

Then reset variables in ibp_interface/Kira/install.m:
- $KiraExecutable, as path to Kira executable, e.g., "/home/abc/kira-2.2";
- $FermatExecutable, as path to Fermat executable, e.g., "/home/abc/ferl6/fer64".


Usage
=====

Several examples are provided to explain the basic usage of this tool:
- examples/box - introduction to automatic evaluations of Feynman loop integrals;
- examples/higgs_RR - introduction to automatic evaluations of phase-space integrations using reverse unitarity;
- examples/tt - introduction to automatic evaluations and manual evaluations in case that automatic evaluations cannot give satisfactory results, including options setting, computing with given epsilon values and fitting;
- examples/sunrise - introduction to usage of differential equations solver, including validations of the results and computations of asymptotic expansions;
- examples/gaugelink - introduction to automatic evaluations of integrals with gauge link.
- examples/usr_defined_ending - introduction to user defined ending systems and boundary integrals when performing manual computation.
- examples/prescription - introduction to redefinition of Feynman prescription.
- examples/randomD0 - introduction to automatic evaluations in any space-time dimension.

A folder named "backup" is attached in each example, which contains some outputs during the evaluations serving as benchmarks.

NOTE: the prefactor of each loop integral is (1/(i Pi^(2-eps)))^L, where eps = (4-D)/2 is the dimensional regulator and L is the loop number. For definition of phase-space integrations, please see at https://gitlab.com/multiloop-pku/amflow/-/issues/1.


Contact
=======

If you have any questions or advices, please do not hesitate to contact us: xiao.liu@physics.ox.ac.uk, yqma@pku.edu.cn.