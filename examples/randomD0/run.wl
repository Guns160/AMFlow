(* ::Package:: *)

(*load the package*)
current = If[$FrontEnd===Null,$InputFileName,NotebookFileName[]]//DirectoryName;
Get[FileNameJoin[{current, "..", "..", "AMFlow.m"}]];


(*set ibp reducer, could be "FiniteFlow+LiteRed" or "Kira"*)
SetReductionOptions["IBPReducer" -> "Kira"];


(*configuration of integral family*)
AMFlowInfo["Family"] = bubble;
AMFlowInfo["Loop"] = {l1, l2};
AMFlowInfo["Leg"] = {};
AMFlowInfo["Conservation"] = {};
AMFlowInfo["Replacement"] = {};
AMFlowInfo["Propagator"] = {l1^2-1, l2^2-1, (l1+l2)^2-1};
AMFlowInfo["Cut"] = {0,0,0};
AMFlowInfo["Numeric"] = {};
AMFlowInfo["NThread"] = 4;


(*"D0" \[Rule] 4, by default*)
(*by changing this option to D0, where D0 could be any rational number in principle, SolveIntegrals will compute integrals with D = D0-2eps and give expansions near eps=0*)
SetAMFOptions["D0" -> 6];


(*evaluate given integrals with given precision goal up to given eps order*)
(*values of masters are also included*)
integrals = {j[bubble,1,1,0], j[bubble,1,1,1]};
precision = 20;
order = 4;
sol6D = SolveIntegrals[integrals, precision, order];
Put[sol6D, FileNameJoin[{current, "sol6D"}]];


(*also compute with D=4-2eps*)
SetAMFOptions["D0" -> 4];
sol4D = SolveIntegrals[integrals, precision, order];
Put[sol4D, FileNameJoin[{current, "sol4D"}]];


(*check the results with difference equations of master integrals which can be derived from dimensional recurrence relations*)
(*I[d-2] \[Equal] A[d] . I[d], where I[d] is a list of master integrals (in d-dimension) and A[d] is a matrix*)
(*here the two master integrals are j[bubble,1,1,0] and j[bubble,1,1,1]*)
A = {{1/4*(-2 + d)^2, 0}, {-1/4*(-2 + d)^2, 1/3*(-3 + d)*(-2 + d)}};
(integrals/.sol4D)-(A/.d->6-2eps) . (integrals/.sol6D)+O[eps]^1


Quit[];
