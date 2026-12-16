(set-logic QF_BV)
(assert (not (and true (= ((_ sign_extend 32) (_ bv27 32)) (_ bv27 64)))))
(check-sat)
