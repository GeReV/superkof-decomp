unit RtlSetC;
{ The runtime set of CMONKEY's game code (the CGA build: EMONKEY's set without Dos.Intr) (step 0 of the rebuild): one call that
  reaches exactly the 39 runtime entries the game calls, so any harness that uses this unit
  links a Dos/Crt/System byte-identical to the original's. Comments name each System entry. }
{$DEFINE CGA}
{$I RTLSET.INC}

end.
