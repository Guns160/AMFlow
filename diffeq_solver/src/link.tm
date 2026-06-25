:Evaluate:      BeginPackage["DESolver`"]

:Evaluate:      Begin["`Private`"]



:Begin:
:Function:      diffeqcache
:Pattern:       diffeqcache[diffeq_String, options_String]
:Arguments:     {diffeq, options}
:ArgumentTypes: {String, String}
:ReturnType:     Manual
:End:

:Begin:
:Function:      clearcache
:Pattern:       clearcache[name_String]
:Arguments:     {name}
:ArgumentTypes: {String}
:ReturnType:     Manual
:End:

:Begin:
:Function:      inquirecache
:Pattern:       inquirecache[]
:Arguments:     {}
:ArgumentTypes: {}
:ReturnType:     Manual
:End:


:Begin:
:Function:      amflow
:Pattern:       amflow[diffeq_String, pattern_String, bexp_String, method_String, options_String]
:Arguments:     {diffeq, pattern, bexp, method, options}
:ArgumentTypes: {String, String, String, String, String}
:ReturnType:     Manual
:End:

:Evaluate:      amflow::usage = "amflow[diffeq, pattern, bexp, method, options] ."


:Begin:
:Function:      regularexpansion
:Pattern:       regularexpansion[diffeq_String, bc_String, expansion_String, options_String]
:Arguments:     {diffeq, bc, expansion, options}
:ArgumentTypes: {String, String, String, String}
:ReturnType:     Manual
:End:

:Evaluate:      regularexpansion::usage = "regularexpansion[diffeq, bc, expansion, options] ."

:Begin:
:Function:      calcrun
:Pattern:       calcrun[diffeq_String, bc_String, run_String, options_String]
:Arguments:     {diffeq, bc, run, options}
:ArgumentTypes: {String, String, String, String}
:ReturnType:     Manual
:End:

:Evaluate:      calcrun::usage = "calcrun[diffeq, bc, run, options] ."

:Begin:
:Function:      regularmatching
:Pattern:       regularmatching[diffeq_String, bc_String, expansion_String, boundary_String, options_String]
:Arguments:     {diffeq, bc, expansion, boundary, options}
:ArgumentTypes: {String, String, String, String, String}
:ReturnType:     Manual
:End:

:Evaluate:      regularmatching::usage = "regularmatching[diffeq, bc, expansion, boundary, options] ."

:Begin:
:Function:      matchingrun
:Pattern:       matchingrun[diffeq_String, bc_String, start_String, end_String, poles_String, options_String]
:Arguments:     {diffeq, bc, start, end, poles, options}
:ArgumentTypes: {String, String, String, String, String, String}
:ReturnType:     Manual
:End:

:Evaluate:      matchingrun::usage = "matchingrun[diffeq, bc, start, end, poles, options] ."


:Begin:
:Function:      findbehavior
:Pattern:       findbehavior[diffeq_String, x1_String, options_String]
:Arguments:     {diffeq, x1, options}
:ArgumentTypes: {String, String, String}
:ReturnType:     Manual
:End:

:Begin:
:Function:      singularmatching
:Pattern:       singularmatching[diffeq_String, bc_String, expansion_String, boundary_String, options_String]
:Arguments:     {diffeq, bc, expansion, boundary, options}
:ArgumentTypes: {String, String, String, String, String}
:ReturnType:     Manual
:End:

:Evaluate:      singularmatching::usage = "singularmatching[diffeq, bc, expansion, boundary, options] ."

:Begin:
:Function:      boundaryorder
:Pattern:       boundaryorder[diffeq_String, pattern_String, expansion_String, options_String]
:Arguments:     {diffeq, pattern, expansion, options}
:ArgumentTypes: {String, String, String, String}
:ReturnType:     Manual
:End:

:Evaluate:      boundaryorder::usage = "boundaryorder[diffeq, pattern, expansion, options] ."

:Begin:
:Function:      singularexpansion
:Pattern:       singularexpansion[diffeq_String, pattern_String, boundaryexpansion_String, expansion_String, options_String]
:Arguments:     {diffeq, pattern, boundaryexpansion, expansion, options}
:ArgumentTypes: {String, String, String, String, String}
:ReturnType:     Manual
:End:

:Evaluate:      singularexpansion::usage = "singularexpansion[diffeq, pattern, boundaryexpansion, expansion, options] ."

:Begin:
:Function:      inputorder
:Pattern:       inputorder[diffeq_String, expansion_String, options_String]
:Arguments:     {diffeq, expansion, options}
:ArgumentTypes: {String, String, String}
:ReturnType:     Manual
:End:

:Evaluate:      inputorder::usage = "inputorder[diffeq, expansion, options] ."

:Begin:
:Function:      singulargeneral
:Pattern:       singulargeneral[diffeq_String, pattern_String, boundaryexpansion_String, expansion_String, options_String]
:Arguments:     {diffeq, pattern, boundaryexpansion, expansion, options}
:ArgumentTypes: {String, String, String, String, String}
:ReturnType:     Manual
:End:

:Evaluate:      singulargeneral::usage = "singulargeneral[diffeq, pattern, boundaryexpansion, expansion, options] ."


:Begin:
:Function:      regularintegrate
:Pattern:       regularintegrate[regser_String, x0_String, x1_String, x2_String, options_String]
:Arguments:     {regser, x0, x1, x2, options}
:ArgumentTypes: {String, String, String, String, String}
:ReturnType:     Manual
:End:

:Evaluate:      regularintegrate::usage = "regularintegrate[regser, x0, x1, x2, options] ."

:Begin:
:Function:      singularintegrate
:Pattern:       singularintegrate[asyser_String, beh_String, x0_String, x1_String, x2_String, options_String]
:Arguments:     {asyser, beh, x0, x1, x2, options}
:ArgumentTypes: {String, String, String, String, String, String}
:ReturnType:     Manual
:End:

:Evaluate:      singularintegrate::usage = "singularintegrate[asyser, beh, x0, x1, x2, options] ."


:Begin:
:Function:      computeregularseries
:Pattern:       computeregularseries[diffeq_String, regser_String, x0_String, options_String]
:Arguments:     {diffeq, regser, x0, options}
:ArgumentTypes: {String, String, String, String}
:ReturnType:     Manual
:End:

:Evaluate:      computeregularseries::usage = "computeregularseries[diffeq, regser, x0, options] ."

:Begin:
:Function:      computesingularseries
:Pattern:       computesingularseries[diffeq_String, asyser_String, beh_String, x0_String, options_String]
:Arguments:     {diffeq, asyser, beh, x0, options}
:ArgumentTypes: {String, String, String, String, String}
:ReturnType:     Manual
:End:

:Evaluate:      computesingularseries::usage = "computesingularseries[diffeq, asyser, beh, x0, options] ."



:Evaluate:      End[]

:Evaluate:      EndPackage[]