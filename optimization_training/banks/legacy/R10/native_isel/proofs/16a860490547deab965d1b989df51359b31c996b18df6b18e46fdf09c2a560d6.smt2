(set-logic QF_BV)
(assert (not (and true (= (_ bv8 32) (_ bv8 32)))))
(check-sat)
