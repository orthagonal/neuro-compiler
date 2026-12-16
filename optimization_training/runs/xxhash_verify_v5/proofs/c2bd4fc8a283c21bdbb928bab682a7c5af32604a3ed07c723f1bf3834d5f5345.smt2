(set-logic QF_AUFBV)
(set-option :timeout 5000)
(assert (not (= (_ bv803 32) (_ bv803 32))))
(check-sat)
