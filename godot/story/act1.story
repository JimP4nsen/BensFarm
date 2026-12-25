# Act 1: The key. From Ben's arrival to the opened well. The format is explained in core/story.h.
#
# Why Ben fled is not decided (todo.md, open questions): nobody may say it here. People ask, and the
# player picks how he changes the subject.
#
# Nodes the game looks for:
#   morning        every morning, also after loading (the game was saved just before it)
#   town           when Ben comes into town
#   marta iwan grete lo tobias aas quill wick lunch cat   talking to them
#   house_stove house_table house_books   things in the house (the stove cooks pepper oil once Iwan showed how)
#   well           at the well, as long as it cannot be repaired;  well_repaired: right afterwards
#   first_descent  before the first way down;  skill_point  back home after the first cleared room
#   basket         back home after beating the Rootmother (also the morning after);  fence  the field's fence by the pond
#   wheel          back home after beating the Miller
#   board          the notice board;   present_<person>, present_loved_<person>   after a present
# Events for the game: shop, anvil (their menus), present_<person> (choose a present), skills (choose a skill),
# gate (the farm is built again with the gate in the hedge, and Lunch walks through it),
# cat_follows (the cat leaves town; from now on it is on the farm).

# --- What to do next -------------------------------------------------------------------------

# The footprints come first: they are gone once Lunch is found, and the morning is the time for them.
goal [footprints, !met_lunch] Follow the wet footprints to the well
goal [met_lunch, asked_down, winch_parts, well<1] Repair the well ({money}/80 coins)
# Day 1 starts with what Ben has: a ripe row and a bag of seeds. Grete is at the cart.
goal [!met_grete, ripe>=1] Harvest the ripe carrots south of the house
goal [!met_grete] Meet Grete at the cart in town, east along the road
goal [!met_iwan] Meet the innkeeper in town
goal [!met_marta] Meet the smith in town
goal [met_lunch, !asked_down, met_iwan] Ask Iwan about the well
goal [met_iwan, !soup_done] Bring Iwan 3 carrots for his soup ({carrot}/3)
goal [met_grete, !bet_won] Show Lo 6 carrots at once, he only looks ({carrot}/6)
goal [asked_down, soup_done, bet_won, !winch_parts] Ask Marta for the winch parts
goal [well>=1, !first_descent] Climb down the well
# M5c: the morning after the Rootmother.
goal [living_wood] Plant the living wood along the broken fence by the pond
goal [wood_planted, !fence_grown] The living wood grows at night. Sleep on it
goal [fence_grown, !gate] Lunch is shut out by the hedge: cut a little gate
goal [supper_list, !list_iwan] Show Iwan the supper list
goal [list_iwan, !list_wick] Show Wick the supper list
# M7: the Drowned Mill. Tobias hears it once the hedge has its gate.
goal [gate, !mill_open] Something turns under the pond. Ask Tobias in town
goal [brass_wheel, !pump_promised] Show Tobias the brass wheel
goal [pump_promised, !irrigation] Tobias builds the pump tonight. Sleep on it
goal [mill_open, !beat_miller] Go down the well to the Drowned Mill
goal [skill_points>=1] A skill point: choose in the bag (<inventory>) what the rope does
goal [first_descent, met_marta, !hammer] Marta has something for the cellar
# M5a: the pepper oil. Floor 5 is where the Rootmother is, whose roots only die when they burn.
goal [met_iwan, depth>=4, !oil_known] Iwan has something for the roots below
goal [oil_known, !oil_cooked] Cook pepper oil at the stove at home ({pepper}/1 pepper)
goal [first_descent, met_marta, !ore_done] Bring Marta 5 ore ({ore}/5)
goal [well_done, met_iwan, soup_done, !stew_done] Bring Iwan 2 peppers for the stew ({pepper}/2)
goal [well_done, bet_won, !cabbage_done] Bring Grete 3 cabbages ({cabbage}/3)
goal [well_done, met_tobias, !bolts_done] Bring Tobias 4 ore for the bridge ({ore}/4)
goal [first_descent, met_aas, !samples_done] Bring Dr. Aas 3 compost ({compost}/3)
goal [met_wick, met_lunch, !picnic_done] Bring Wick 2 carrots ({carrot}/2)

# What the errands will take: the cart warns before Ben sells it.
need carrot 3 [met_iwan, !soup_done] Iwan's soup
need carrot 6 [met_grete, !bet_won] Lo's bet
need carrot 2 [met_wick, met_lunch, !picnic_done] Wick
need pepper 2 [soup_done, well_done, !stew_done] Iwan's stew
need pepper 1 [oil_known, !oil_cooked] the pepper oil
need cabbage 3 [bet_won, well_done, !cabbage_done] Grete
need ore 5 [first_descent, met_marta, !ore_done] Marta
need ore 4 [well_done, met_tobias, !bolts_done] Tobias
need compost 3 [first_descent, met_aas, !samples_done] Dr. Aas
need money 80 [winch_parts, well<1] the well

chat tobias [!met_tobias]
chat aas [!met_aas]
chat quill [!met_quill]
chat wick [!met_wick]
news quill [met_quill, day>=2, !form_done]
news tobias [met_tobias, well_done, !bolts_done, ore>=4]
news tobias [met_tobias, gate, !mill_open]
news tobias [met_tobias, brass_wheel, !pump_promised]
news aas [met_aas, first_descent, !samples_done, compost>=3]
news wick [met_wick, met_lunch, !picnic_done, carrot>=2]
chat tobias [met_tobias, level_tobias>=1, !tobias_one]
chat tobias [met_tobias, level_tobias>=2, !tobias_two]
chat aas [met_aas, level_aas>=1, !aas_one]
chat aas [met_aas, level_aas>=2, !aas_two]
chat quill [met_quill, level_quill>=1, !quill_one]
chat quill [met_quill, level_quill>=2, !quill_two]
chat wick [met_wick, level_wick>=1, !wick_one]
chat wick [met_wick, level_wick>=2, !wick_two]
news grete [!met_grete]
news lo [!met_grete]
news iwan [!met_iwan]
news iwan [supper_list, !list_iwan]
news wick [list_iwan, !list_wick]
news marta [!met_marta]
news iwan [met_iwan, met_lunch, !asked_down]
news iwan [met_iwan, !soup_done, carrot>=3]
news lo [met_grete, !bet_won, carrot>=6]
news marta [met_marta, asked_down, soup_done, bet_won, !winch_parts]
news marta [met_marta, first_descent, !ore_done, ore>=5]
news marta [met_marta, first_descent, !hammer]
news iwan [soup_done, well_done, !stew_done, pepper>=2]
news iwan [met_iwan, depth>=4, !oil_known]
news grete [bet_won, well_done, !cabbage_done, cabbage>=3]
chat marta [met_marta, level_marta>=1, !marta_one]
chat marta [met_marta, level_marta>=2, !marta_two]
chat iwan [met_iwan, level_iwan>=1, !iwan_one]
chat iwan [met_iwan, level_iwan>=2, !iwan_two]
chat grete [met_grete, level_grete>=1, !grete_one]
chat grete [met_grete, level_grete>=2, !grete_two]
chat lo [met_grete, level_lo>=1, !lo_one]
chat lo [met_grete, level_lo>=2, !lo_two]

# --- Mornings ----------------------------------------------------------------------------------

node morning
  [!arrived] goto arrival
  [day>=2, !footprints, well<1] goto footprints
  [fence_grown, !told_hedge] goto morning_hedge
  [irrigation, !told_pump] goto morning_pump

node arrival
  : The last cart of the night does not stop in Hollowmere. It slows down.
  : Rain. One bag. And in the lining of the bag, a brass key and a letter from a great-aunt Ben has met twice.
  The letter: Dear Ben. If you ever have to leave quickly, the farm is yours.
  The letter: Do not repair the well first. Love, O.
  : The roof leaks onto the left side of the bed. Ben takes the right side.
  : In the morning the rain is gone. There are carrots in the field, and nobody there who could have planted them.
  Ben: A house, a field, a broken well. And nobody here knows my name.
  Ben: It's perfect.
  set arrived

node footprints
  sound clonk
  : Ben wakes up because something in the kitchen goes clonk.
  # One branch only: after the carrot is taken, carrot<1 may hold as well.
  [carrot>=1] goto footprints_carrot
  : The bread bin lies on its side. The crust is still there. The bread is not.
  goto footprints_door

node footprints_carrot
  : The basket lies on its side. One carrot is missing. It left its green top behind, neatly cut.
  take carrot 1
  goto footprints_door

node footprints_door
  : Small wet footprints lead out of the door. Two feet, three toes each.
  : They go straight to the well.
  set footprints

# --- The well ----------------------------------------------------------------------------------

node well
  [footprints, !met_lunch] goto well_lunch
  [winch_parts] goto well_poor
  [asked_down] goto well_waits
  : An old well. The winch hangs down in two pieces, and the bottom is too dark to see.
  Ben: "Do not repair the well first." First before what?

node well_waits
  : Marta has parts for the winch. She wants to know first that somebody in town would miss Ben.
  [!soup_done] : Iwan still waits for his three carrots.
  [!bet_won] : Lo still bets that nothing grows up here.

node well_poor
  : Marta's parts lie ready. Rope, oil and stones for the rim cost 80 coins.

node well_lunch
  : A copper saucepan stands on the rim of the well. Upside down. It has feet.
  : Two round eyes look out from under it. Between them, half a breakfast.
  Ben: That's mine.
  : The saucepan thinks about this. Then it tips the breakfast into the well.
  sound spoon_far
  : It falls for a long time. Far below, somebody catches it. A spoon clinks against a bowl.
  Ben: ...Hello?
  : Nobody answers. But the spoon stops, the way a spoon stops when somebody is listening.
  > Give the saucepan a name. -> well_lunch_name
  > Back away slowly. -> well_lunch_away

node well_lunch_name
  Ben: You took my lunch. So that's your name now.
  : Lunch seems to have expected something worse. It marches off into the field and sits down there like a scarecrow.
  set met_lunch

node well_lunch_away
  : Ben takes a step back. The saucepan takes a step forward. They do this until they are both standing in the field.
  Ben: Fine. Stay. But lunch is at noon, and I eat it.
  : At the word "lunch" the saucepan sits down. It seems to have a name now.
  set met_lunch

node well_repaired
  : The winch squeals, catches, and turns. Ben puts a bowl of soup into the bucket. It seems the polite thing to do.
  : He lets it down until the rope goes slack. He waits. Something takes its time.
  sound spoon_far
  : The bowl comes back up, empty and washed. There is a note in it.
  The note: Brown the onions first next time. And wipe your feet, the door is open now. O.
  Ben: O.
  Ben: Everybody told me she went down. Nobody told me she was still complaining.
  set well_done

node first_descent
  [first_descent] end
  : At the bottom of the well there is no water. There is a door, standing all by itself, in no wall at all.
  : The brass key fits. Of course it does.
  Ben: Wipe my feet. Right.
  set first_descent

# M4: the first skill point. The game tells this once Ben is home with it, also after a defeat.
node skill_point
  [!skill_point] end
  [told_skill_point] end
  set told_skill_point
  : Somewhere between the first turnip and the open door, Ben's hands learned something about the rope. His head has not caught up yet.
  : One skill point. It decides what happens when the rope lands: a cut, a guard, or roots.
  : He can try all three in the training room before he chooses. The bag (<inventory>) has the choice.
  > Choose now. -> skill_choose
  > Later. -> end

node skill_choose
  event skills

# --- M5c: what was in her basket, and the fence on the pond side ------------------------------------

# Told once Ben is home after beating her, so a second win brings nothing new.
node basket
  [!beat_rootmother] end
  [told_basket] end
  set told_basket
  set living_wood
  set supper_list
  : At the top of the well Ben unpacks what he took out of her basket.
  : A length of wood, as long as his arm. It is warm, and it has buds. One of them turns to look at him.
  : And a sheet of paper, folded small and gone soft as cloth. A list.
  The list: SUPPERS FOR THE DOOR. Monday, the Pells. Tuesday, the forge. Wednesday, the shop, both halves.
  : Every house in Hollowmere is on it, once a week, for years. Then the names stop, one after the other.
  : The last year is in one small hand. Every day, the same name, in letters that lean on each other. Not in ink. In mud.
  Ben: "Roots and How to Reason with Them", chapter three: plant it where something is broken.
  Ben: That narrows it down to everything.

node fence
  [gate] goto fence_gate
  [fence_grown] goto fence_hedge
  [wood_planted] : The living wood stands in a row along the gap. It is waiting for the dark, like everything else here.
  [wood_planted] end
  [living_wood] goto fence_plant
  : The fence on the pond side has given up. A post has snapped, and the rails lie in the brambles.
  : Something small has worn a path underneath. Something with three toes.

node fence_plant
  : The fence on the pond side has given up. Brambles hold up what is left of it.
  : The living wood twitches in Ben's bag, the way a dog twitches near a door.
  > Plant the living wood along the gap. -> fence_planted
  > Not yet. -> end

node fence_planted
  clear living_wood
  set wood_planted
  : Ben pushes the wood into the soil, a hand apart, all along the gap. Nothing happens.
  sound rustle
  : Then every bud turns towards the field, as if somebody had called its name.
  Ben: Tomorrow, then.

# --- M7: the Drowned Mill, and what comes home from it -----------------------------------------------

# Told once Ben is home after beating the Miller.
node wheel
  [!beat_miller] end
  [told_wheel] end
  set told_wheel
  set brass_wheel
  : Ben has carried a brass wheel up the rope. It is as wide as a dinner plate, and it is still turning.
  : He puts it down on the grass. It rolls a little way towards the pond, and waits.
  Ben: Somebody ought to look at that. Somebody with a pencil behind each ear.

node morning_pump
  set told_pump
  sound water
  : A new sound this morning. Clack, and a gulp, and clack.
  : On the bank of the pond stands a wheel in a wooden frame, and from it a gutter runs to the field.
  : Everything in the field is wet. Nobody has carried a can.
  [met_lunch] : Lunch sits underneath the gutter, lid open, being rained on by choice.
  : On the frame is a note, in pencil.
  The note: Waters both fields. Not the meadow, that's uphill. T. Renn.
  The note: I came by night so I wouldn't have to look at the well.

# Stamina: yesterday Ben worked until he fell. Dr. Aas found him and carried him home; Farm::collapse took her fee
# (a fifth of his coins), the game says how much. Told when he wakes, after the morning.
node collapsed
  [!today_collapsed] end
  [today_told_collapsed] end
  set today_told_collapsed
  [!met_aas] goto collapsed_note
  [aas_carried] goto collapsed_again
  set aas_carried
  : Ben wakes in his own bed with his boots still on. There is a wet cloth on his forehead and a glass of water by the bed.
  Dr. Aas: Awake. Good. You were lying face down in your field, arguing with a carrot. The carrot was winning.
  Dr. Aas: I carried you home. You are heavier than you look. My fee is out of your purse; the carrying was extra.
  [met_lunch] : Lunch sits at the foot of the bed, holding one of Ben's boots like something it has won.
  Dr. Aas: Eat something at your table before you work, and stop before your hands do. Good day.

node collapsed_again
  : Ben wakes in his own bed again. The glass of water is there again. Beside it stands a smaller one, labelled IN CASE.
  Dr. Aas: Twice. I have started a chart about you. Eat. Rest. Stop before you fall over, not after.
  [met_lunch] : Lunch has both boots this time.
  Dr. Aas: The fee is the same. My back is not.

node collapsed_note
  : Ben wakes in his own bed with his boots still on. He does not remember the way home.
  : On the table lies a note in a tidy, slanting hand.
  The note: Found you in your field. Carried you home. Fee taken from your purse.
  The note: Eat, then work, then sleep. In that order. S. Aas, apothecary.

node morning_hedge
  set told_hedge
  sound grow
  : In the night something outside creaked, slowly, like a ship.
  : The gap on the pond side is gone. A hedge stands there, as tall as Ben, knitted so tight that the light has trouble with it.
  : On the pond side of it sits Lunch. It is holding a spoon. It looks personally betrayed.

node fence_hedge
  : The hedge holds. Lunch sits on the other side of it and very pointedly does not look at Ben.
  > Cut a little gate. -> fence_cut
  > Leave it. -> end

node fence_cut
  set gate
  event gate
  sound snip
  : Ben cuts a gap in the middle, the width of a saucepan and a bit. The hedge lets him, as if it had expected this.
  : Two rails from the old fence, a loop of red rope for a latch. A gate.
  : Lunch gets up.

node fence_gate
  : The little gate. Its latch is a loop of red rope. Lunch shuts it behind itself about half the time.
  : The pond is right on the other side. Fetching water has never been so short.

node lunch
  : Lunch looks up from under its rim.
  > [carrot>=1, !today_lunch] Give it a carrot. -> lunch_carrot
  > Knock on the lid. -> lunch_knock
  > Leave it alone. -> end

node lunch_carrot
  take carrot 1
  set today_lunch
  : Lunch holds the carrot as if somebody had given it a medal. Then it carries half of it to the well.
  : In return it digs something out of the soil and puts it on Ben's boot.
  give compost 1

node lunch_knock
  sound clonk
  : It sounds hollow and a little offended.

# --- Into town ---------------------------------------------------------------------------------

node town
  [seen_town] end
  set seen_town
  : Hollowmere. One road, one inn, one smithy, and a shop with two opinions.
  : Three curtains move. One of them waves.

node board
  : The notice board of Hollowmere.
  : "LOST: one ladder. Last seen going down."
  : "THE INN IS OPEN. It was always open. Please come back. I. Pell."
  [!met_iwan] : "WHY IS THE NEW ONE HERE? Bets at the inn."
  [met_iwan] goto board_bets

node board_bets
  : "WHY IS THE NEW ONE HERE? Bets at the inn. Debts 3 to 1. Love 5 to 1. Murder 12 to 1. The weather 100 to 1."
  [said_weather] : Somebody has put a lot of money on the weather.
  [said_knots] : Below it, in fresh ink: "Knots 8 to 1."
  [said_food] : Below it, in fresh ink: "The food 20 to 1. Thank you. I. Pell."

# --- Iwan ----------------------------------------------------------------------------------------

node iwan
  [!met_iwan] goto iwan_first
  [!today_iwan] friend iwan 1
  set today_iwan
  [supper_list, !list_iwan] goto iwan_list
  [level_iwan>=1, !iwan_one] goto iwan_one
  [level_iwan>=2, !iwan_two] goto iwan_two
  [well_done, soup_done, !stew_asked] goto iwan_stew_ask
  [depth>=4, !oil_known] goto iwan_oil
  [well_done] Iwan: Ben! Sit anywhere. I mean that, every chair is free.
  [!well_done, met_lunch] Iwan: You look like a man who has seen a saucepan.
  [!well_done, !met_lunch] Iwan: Our farmer! What can I do for you? Please say "soup".
  > [met_lunch, !asked_down] Something lives in my well. -> iwan_down
  > [!soup_done, carrot>=3] Three carrots, as ordered. -> iwan_soup
  > [well_done, soup_done, !stew_done, pepper>=2] Two peppers for the stew. -> iwan_stew
  > How is the inn? -> iwan_chat
  > I brought you something. -> iwan_present
  > Good day, Iwan. -> end

node iwan_first
  Iwan: A guest! No, wait. Don't move. Let me enjoy this.
  Iwan: You're the new one from Odette's farm. Iwan Pell, the inn. Welcome to Hollowmere. Why are you here?
  > The weather. -> iwan_weather
  > Do you know how many knots there are? -> iwan_knots
  > I heard the food is good. -> iwan_food

node iwan_weather
  Ben: The weather.
  Iwan: It has rained for nine days.
  Ben: I like a weather that makes up its mind.
  set said_weather
  goto iwan_first_soup

node iwan_knots
  Ben: Do you know how many knots I can tie with my eyes shut? Fourteen. Watch.
  : Four knots later Iwan has forgotten what he asked.
  set said_knots
  goto iwan_first_soup

node iwan_food
  Ben: I heard the food is good.
  Iwan: From whom? No, really, from whom? I want to send them something.
  set said_food
  goto iwan_first_soup

node iwan_first_soup
  Iwan: Well. I'll put you down as "undecided". There's a small pool going, nothing personal.
  Iwan: Now. I have water, an onion and a reputation. Bring me three carrots and I'll have soup. I pay 40 coins.
  Iwan: A full house again, think of it! Or a full chair. One starts with a chair.
  set met_iwan
  set today_iwan
  friend iwan 1
  > [met_lunch] Something lives in my well. -> iwan_down
  > [carrot>=3] I have three carrots right here. -> iwan_soup
  > I'll see what I can do. -> end

node iwan_soup
  take carrot 3
  give money 40
  friend iwan 4
  set soup_done
  : The soup is orange. It is very good. Somebody from across the street comes in and pretends to look for the owner.
  Iwan: Two chairs! Ben, that's double!
  Iwan: If you don't turn up one day, I'll notice by noon. That's a promise. That's when the soup is ready.

node iwan_down
  Ben: Something lives in my well. It has a spoon.
  : Iwan puts down the glass he is drying. He picks it up again, and dries it again.
  Ben: My great-aunt Odette. Where did she go?
  : Iwan points at the floor.
  Ben: She's dead?
  Iwan: No, no. Down. She's gone down. We don't say the other word, because it isn't true, and because she'd hear it.
  Iwan: Marta knows more. She made the hinges. Ask her what for, I never had the courage.
  set asked_down

node iwan_stew_ask
  Iwan: I went past the farm last night. There was singing in your well. Out of tune. I haven't slept so well in a year.
  Iwan: Odette's favourite was the pepper stew. If I cook it again, do you think she'd smell it down there? Two peppers. 90 coins.
  set stew_asked
  > [pepper>=2] Here, two peppers. -> iwan_stew
  > I'll grow some. -> end

node iwan_stew
  take pepper 2
  give money 90
  friend iwan 5
  set stew_done
  : The stew needs three hours. By the second one the inn has seven guests and an argument about salt.
  Iwan: Every street used to take turns, you know. Cooking for her. There was a list on the wall, right there.
  Iwan: I don't know who was the first to forget. I only know I was the second.

# M5a: once floor 3 is open. Odette's knees are a joke of Iwan's; nobody says why Ben fled.
node iwan_oil
  Iwan: Ben. You smell of the cellar. Of roots, to be exact. Wet ones.
  Iwan: Odette came in every autumn for a flask of my pepper oil. "For the roots," she said. I thought she meant her knees.
  Ben: Something big is rooted behind the last door. What did Odette say about it?
  Iwan: "Cut them and they grow back. Unless they burn." So you want them to burn. Listen.
  Iwan: One pepper, chopped fine, seeds and all. A pan of oil, low, until it smells like an argument.
  Iwan: Strain it into a flask and rub it on the blade before you cut. The first root it bites into goes up like kindling.
  Iwan: Three blades to a flask. Don't rub your eyes afterwards. Don't ask me how I know.
  : Ben can cook pepper oil at the stove at home now, from one pepper of his own.
  set oil_known
  friend iwan 1
  goto iwan

# M5c: the list from her basket. Over the stew he has told Ben about it already.
node iwan_list
  set list_iwan
  friend iwan 3
  : Ben puts the list on the bar. Iwan stops drying the glass in the middle of a turn.
  [stew_done] goto iwan_list_known
  Iwan: "Suppers for the door. Monday, the Pells." That's us. That's my father's hand.
  Iwan: I knew there was a list once. I didn't know we were the first on it. Every street, every week. For her.
  Iwan: And then we stopped, one after the other, and nobody said it out loud.
  goto iwan_list_hand

node iwan_list_known
  Iwan: That's it. The list from my wall. I told you about it over the stew, and you went and fetched it. From down there.
  Iwan: Look, there I stop. Second from the top. I wrote "ill" next to it. I wasn't ill.
  goto iwan_list_hand

node iwan_list_hand
  Iwan: But who kept the last year? Every day, the same small hand. Mud, not ink.
  [!list_wick] Iwan: I know one person in Hollowmere who writes in mud. On my windows, mostly. Ask Wick.
  [list_wick] Ben: Wick.
  [list_wick] Iwan: Of course it was. A child, every day, and the rest of us busy not saying it out loud.

node iwan_chat
  [!iwan_chat1] goto iwan_chat1
  [!iwan_chat2] goto iwan_chat2
  [well_done, !iwan_chat3] goto iwan_chat3
  Iwan: Quiet. But a hopeful sort of quiet.

node iwan_chat1
  set iwan_chat1
  Iwan: I have eleven beds and one guest. He is a moth. He pays in company.

node iwan_chat2
  set iwan_chat2
  Iwan: Grete says Lo takes too much for cabbages. Lo says Grete gives away too many seeds. They've said it every day for thirty years.
  Iwan: One day one of them will be ill, and it'll be so quiet in that shop that we'll all have to go and argue there in turns.

node iwan_chat3
  set iwan_chat3
  Iwan: Somebody left a spoon on my doorstep this morning. Clean. With a note: "Yours, I think. Since the harvest before last."

node iwan_present
  [today_present_iwan] Iwan: Another one? You'll make the moth jealous. Tomorrow, Ben.
  [!today_present_iwan] event present_iwan

node present_iwan
  Iwan: For me? I'll put it behind the bar, where people can ask about it.

node present_loved_iwan
  Iwan: Carrots! Do you know what this is? This is a Thursday with guests in it.

node iwan_one
  set iwan_one
  Iwan: Can I tell you something about the pool? I opened it because I'm nosy. But people came in to place a bet.
  Iwan: Then they stayed for a drink. You haven't said one true word about yourself, and you've filled two chairs.
  Ben: You're welcome.
  Iwan: Whatever it is, I hope it's the weather.
  goto iwan

node iwan_two
  set iwan_two
  Iwan: I've been thinking about your bag. You pack like somebody who leaves. Everything on top, nothing for later.
  Iwan: Give it here. Carrots to the left, peppers in the cloth, so. Now there's room for one more of each.
  : From now on Ben takes 4 carrots and 4 peppers down into the cellar.
  goto iwan

# --- Marta ---------------------------------------------------------------------------------------

node marta
  [!met_marta] goto marta_first
  [!today_marta] friend marta 1
  set today_marta
  [asked_down, soup_done, bet_won, !winch_parts] goto marta_parts
  [level_marta>=1, !marta_one] goto marta_one
  [level_marta>=2, !marta_two] goto marta_two
  [first_descent, !ore_asked] goto marta_ore_ask
  [first_descent, !hammer] goto marta_hammer
  [well_done] Marta: Still got all your fingers. Good. What do you need?
  [!well_done] Marta: Talk. I can hammer and listen.
  > Can you look at my scythe? -> marta_anvil
  > [asked_down, !winch_parts] You made hinges for my well. -> marta_hinges
  > [first_descent, !ore_done, ore>=5] Five pieces of ore. -> marta_ore
  > What are you making? -> marta_chat
  > I brought you something. -> marta_present
  > Good day, Marta. -> end

node marta_first
  : The smith does not look up. She hits something flat that was already flat.
  Marta: Voss. Marta. If it's broken, put it there. If it's you that's broken, the apothecary is closed.
  Ben: I'm Ben. From the farm.
  Marta: I know. That's Odette's scythe you've got there. I made it. You hold it like a broom.
  Ben: It's been a good broom.
  : The corner of her mouth moves, about as much as a good hinge.
  Marta: Bring me ore and coins and I'll make it a better one. Don't ask me where ore comes from. I don't ask you where you come from.
  set met_marta
  set today_marta
  friend marta 1
  > [asked_down] You made hinges for my well. -> marta_hinges
  > That's fair. -> end

node marta_anvil
  event anvil

node marta_hinges
  [soup_done, bet_won] goto marta_parts
  Marta: ...Iwan talks too much.
  Marta: Yes. Hinges, for the door down there. Good ones. And yes, I've got the parts for your winch. They've been lying here for a year.
  Marta: You're not getting them. Not yet. The last one who went down alone, I noticed after three days. Three.
  Marta: Find somebody in this town who'd miss you by lunchtime. Better two. Then come back.
  [!soup_done] : Iwan still needs his carrots. He would notice a missing guest.
  [!bet_won] : And Lo has a bet to lose.

node marta_parts
  Marta: Iwan came by. He asked if I'd seen you today. You were an hour late for soup.
  Marta: Then Lo came by. Said he didn't care where you were. Said it twice.
  Marta: That's two. Here: the pawl, the crank, four bolts. No charge, I was tired of looking at them.
  Marta: The rest costs you about 80 coins. And keep the load straight when you wind it up, or you'll do it twice.
  Ben: The letter said not to repair the well first.
  Marta: And did you?
  Ben: ...No. I suppose I did the soup first.
  Marta: Clever old goat.
  friend marta 3
  set winch_parts

node marta_ore_ask
  Marta: You've been down. Don't tell me. You have that look, like somebody who's been sworn at by a vegetable.
  Marta: One thing. Bring me five pieces of ore from there. Not for your scythe. I want to look at it. I pay 60 coins.
  set ore_asked
  goto marta_hammer

# M4: the second weapon. Lent, not given: it stays Marta's.
node marta_hammer
  : Marta takes a hammer off the wall. Its head is the size of a loaf, its handle black from her hands.
  Marta: Take this down with you. A scythe is for things that stand in rows and wait their turn.
  Marta: Things down there don't wait. Hit one properly with this and it goes flying into its friends.
  Ben: It's heavier than it looks.
  Marta: So's the work. Swing it late, and let it fall. I want it back, by the way. Not today.
  : Marta lends Ben her hammer. In the bag (<inventory>) he chooses which of the two he takes along. Her work at the anvil counts for both.
  set hammer
  > [ore>=5, !ore_done] I've got your ore already. -> marta_ore
  > Thanks, Marta. -> end

node marta_ore
  take ore 5
  give money 60
  friend marta 5
  set ore_done
  : Marta breaks a piece open with one blow. It is the colour of old honey inside. She looks at it for a long time.
  Marta: I made Odette's last blade from this. A week later she didn't come back, and I thought: it broke. I made it badly, and it broke.
  Marta: It can't have. Look at that grain. You couldn't break that if you wanted to.
  : She turns back to the fire. It seems to need a lot of looking after today.

node marta_chat
  [!marta_chat1] goto marta_chat1
  [!marta_chat2] goto marta_chat2
  [well_done, !marta_chat3] goto marta_chat3
  Marta: Nails. The world is mostly nails.

node marta_chat1
  set marta_chat1
  Marta: A gate for the mayor. He wants it to look open when it's closed. I told him that's called a hole.

node marta_chat2
  set marta_chat2
  Marta: A horseshoe. We have no horse. But if one comes by, I don't want to be the one who wasn't ready.

node marta_chat3
  set marta_chat3
  Marta: A bell. For your winch. If you ring it, I come. I don't climb down, I pull you up. That's the deal.

node marta_present
  [today_present_marta] Marta: You've already given me something today. I haven't finished being polite about that one.
  [!today_present_marta] event present_marta

node present_marta
  Marta: Hm. Thanks. Put it next to the thing that's on fire. No. The other thing.

node present_loved_marta
  Marta: Now that's a present. People always bring flowers. What do you hammer out of flowers?

node marta_one
  set marta_one
  Marta: You never asked why I don't ask.
  Ben: Why don't you?
  Marta: Because I came here the same way. One bag, at night. Twenty-two years ago. Nobody's won that pool yet either.
  goto marta

node marta_two
  set marta_two
  Marta: From now on you pay for the coal and not for my time. My time's better when you're in it. Don't make a face.
  : From now on Marta's work on the scythe costs a quarter less.
  goto marta

# --- Grete and Lo -------------------------------------------------------------------------------

node grete
  [!met_grete] goto grete_first
  # Nobody may end up without seeds and without money.
  [money<15, carrot_seed<1, cabbage_seed<1, pepper_seed<1, !today_seeds] goto grete_seeds
  [!today_grete] friend grete 1
  set today_grete
  [level_grete>=1, !grete_one] goto grete_one
  [level_grete>=2, !grete_two] goto grete_two
  [well_done, bet_won, !cabbage_asked] goto grete_cabbage_ask
  Grete: Good morning, dear! Don't listen to Lo. Whatever it was.
  > Show me what you have. -> shop
  > [cabbage_asked, !cabbage_done, cabbage>=3] Three cabbages. -> grete_cabbage
  > What's new? -> grete_chat
  > I brought you something. -> grete_present
  > Good day, Grete. -> end

node lo
  [!met_grete] goto grete_first
  [!today_lo] friend lo 1
  set today_lo
  [!bet_won, carrot>=6] goto bet_won
  [level_lo>=1, !lo_one] goto lo_one
  [level_lo>=2, !lo_two] goto lo_two
  [bet_won] Lo: The farmer. I have sold half a cabbage less this week because of you.
  [!bet_won] Lo: Well? Six carrots? No? I'm in no hurry. I'm winning.
  > Show me what you have. -> shop
  > What's new? -> lo_chat
  > I brought you something. -> lo_present
  > Good day, Lo. -> end

node shop
  event shop

node grete_first
  Grete: You must be Ben! You have Odette's ears.
  Lo: He has perfectly ordinary ears.
  Grete: I'm Grete, that's Lo. We have the shop together. I sell, he buys.
  Lo: I buy too dear, and she sells too cheap. It's a wonder we have a door.
  Grete: Here, two cabbage seeds, as a welcome. Put them in the soil, water them every day, and three mornings later you have cabbage.
  give cabbage_seed 2
  Lo: He'll have mud. Nothing has come up on that farm since Odette left. I bet you a cabbage.
  Ben: A cabbage that what?
  Lo: That you can't show me six carrots. All at once. From your own field.
  Grete: He'll pay, too. He hates it, it's lovely to watch.
  set met_grete
  set today_grete
  set today_lo
  friend grete 1
  friend lo 1
  > [carrot>=6] Like these six? -> bet_won
  > Show me what you have. -> shop
  > You're on. -> end

node bet_won
  : Ben puts six carrots on the counter, one after the other. Lo counts them. Then he counts them from the other side.
  Lo: They're small.
  Grete: Lo.
  Lo: They're carrots. Here. Half a cabbage.
  Grete: LO.
  Lo: And the other half. I was getting to it.
  give cabbage 1
  Grete: And these are from me, for the look on his face.
  give pepper_seed 2
  friend lo 4
  friend grete 4
  set bet_won
  Lo: Bring the next ones too. Somebody has to keep an eye on you. On them. On the carrots.

node grete_seeds
  Grete: Oh dear. Empty pockets, and not one seed in them? Take these. No, take them. Lo, look at the ceiling.
  Lo: What am I supposed to see there?
  give carrot_seed 5
  set today_seeds
  : Grete has pushed five carrot seeds across the counter.

node grete_cabbage_ask
  Grete: Ben, dear, we need a judge. I say cabbage has to be cut in strips. He says in squares.
  Lo: Strips are for people with no plan.
  Grete: We want to settle it. Bring us three cabbages, we pay 80 coins. Two to cut, and one so that nobody cries.
  set cabbage_asked
  > [cabbage>=3] I have three here. -> grete_cabbage
  > I'll bring three. -> end

node grete_cabbage
  take cabbage 3
  give money 80
  friend grete 5
  friend lo 5
  set cabbage_done
  : Half an hour later there are two bowls on the counter. Ben tries one. Ben tries the other.
  > The strips are better. -> grete_strips
  > The squares are better. -> grete_squares
  > It's the same cabbage. -> grete_same

node grete_strips
  Grete: HA!
  Lo: He was hungry. A hungry man is no judge. Again next year.

node grete_squares
  Lo: I'd like that in writing.
  Grete: Dear, he said it out of pity. Again next year.

node grete_same
  : It becomes very quiet in the shop.
  Grete: Thirty years, Lo.
  Lo: He's young. He'll learn.

node grete_chat
  [!grete_chat1] goto grete_chat1
  [!grete_chat2] goto grete_chat2
  [well_done, !grete_chat3] goto grete_chat3
  Grete: Nothing is new, dear. That's the best thing about it.

node grete_chat1
  set grete_chat1
  Grete: The mayor was here. He bought one candle and asked three times whether everything is calm. Who asks that three times?

node grete_chat2
  set grete_chat2
  Grete: You can spread compost on what's growing. It makes up a whole day. Odette always had some. She never said from where.

node grete_chat3
  set grete_chat3
  Grete: The soil behind the shop is dark again. Do you know how long I haven't seen that? I went and stood in it. In my good shoes.

node grete_present
  [today_present_grete] Grete: You've spoiled me enough for one day. Give Lo something, he's watching.
  [!today_present_grete] event present_grete

node present_grete
  Grete: Oh, you shouldn't have! No, let go of it, dear. I only said that.

node present_loved_grete
  Grete: Peppers! I'll put one in Lo's tea. Don't tell him. Tell me what he says.

node grete_one
  set grete_one
  Grete: Between the two of us: the shop doesn't make any money. It hasn't for years.
  Ben: And Lo?
  Grete: Lo thinks I don't know. He puts his own savings into the till on Sundays. And I take them out again and buy cabbages from him.
  goto grete

node grete_two
  set grete_two
  Grete: You get the family price from now on. We have no family, so it was never used. It's like new.
  : From now on seeds cost a fifth less. Grete rounds up, Lo is listening.
  goto grete

node lo_chat
  [!lo_chat1] goto lo_chat1
  [!lo_chat2] goto lo_chat2
  [well_done, !lo_chat3] goto lo_chat3
  Lo: Prices. Prices are new. Every day.

node lo_chat1
  set lo_chat1
  Lo: I keep three carrots and three peppers back when you sell me everything. You'll want to eat something, where you're going.
  Ben: Where am I going?
  Lo: How should I know. I sell cabbages.

node lo_chat2
  set lo_chat2
  Lo: Iwan owes us for eleven candles. Grete says they were a present. We have sold him eleven presents.

node lo_chat3
  set lo_chat3
  Lo: Somebody has been putting coins into our till at night. Old ones. Wet. I counted them twice and said nothing.

node lo_present
  [today_present_lo] Lo: Two presents in one day? What do you want? Out with it.
  [!today_present_lo] event present_lo

node present_lo
  Lo: What does it cost? Nothing? That's suspicious. I'll keep it.

node present_loved_lo
  Lo: A whole cabbage. Not a half one. Hm. The sun is in my eyes.

node lo_one
  set lo_one
  Lo: I'll tell you something, and you'll forget it. On the day Odette went down, she came here and paid her bill. All of it.
  Lo: Nobody in this town pays all of it. I should have known then. I only said: "Good day."
  goto lo

node lo_two
  set lo_two
  Lo: I've done the sums. You bring good goods and you don't haggle. That's unbearable. I'm paying you a tenth more, so that it stops.
  : From now on Lo pays a tenth more for everything.
  goto lo

# --- Tobias, the carpenter. His brother went down the well. ----------------------------------------

node tobias
  [!met_tobias] goto tobias_first
  [!today_tobias] friend tobias 1
  set today_tobias
  [brass_wheel, !pump_promised] goto tobias_pump
  [gate, !mill_open] goto tobias_mill
  [level_tobias>=1, !tobias_one] goto tobias_one
  [level_tobias>=2, !tobias_two] goto tobias_two
  [well_done, !bolts_asked] goto tobias_bolts_ask
  Tobias: Ben. Roof still on?
  > [bolts_asked, !bolts_done, ore>=4] Four pieces of ore. -> tobias_bolts
  > What are you measuring? -> tobias_chat
  > I brought you something. -> tobias_present
  > Good day, Tobias. -> end

node tobias_first
  : A man with a pencil behind each ear is measuring the street.
  Tobias: Renn. Tobias. Carpenter. You live under my roof. I mean, I built it. It leaks on the left, doesn't it?
  Ben: On the left side of the bed.
  Tobias: That's where Odette wanted it. "So I get up in time." I'll come by and look at it.
  Tobias: As long as I don't have to go near the well.
  set met_tobias
  set today_tobias
  friend tobias 1

node tobias_bolts_ask
  Tobias: I heard the winch is turning again. You can hear it as far as the bridge. If there was a bridge.
  Tobias: The old one has been lying in the stream for a year. I have the wood. I need bolts. Four pieces of ore, I pay 50 coins.
  set bolts_asked
  > [ore>=4] Four pieces of ore, here. -> tobias_bolts
  > I'll see what I can find. -> end

node tobias_bolts
  take ore 4
  give money 50
  friend tobias 6
  set bolts_done
  : Tobias weighs the ore in his hand, then holds it a little further away from himself.
  Tobias: From down there. Well. Then at least something came back up.

node tobias_mill
  : Tobias is lying in the street with his ear on the ground. He does not get up.
  Tobias: Your pond has gone down by a hand. I measured. And listen. There. Wood on wood, and water behind it.
  Tobias: That's a mill wheel. My grandfather built one here. It stood where your pond is.
  Ben: What happened to it?
  Tobias: The pond did.
  Tobias: Now something has let go of it down there, and it runs again. If you must climb down that well, look for the water.
  Tobias: Stay under the beams. Beams I trust. He never built a floor worth standing on.
  set mill_open

node tobias_pump
  : Tobias turns the wheel over. He finds three letters scratched on the inside, and keeps his thumb on them.
  Tobias: Grandfather's. He signed where only a carpenter would look.
  Tobias: Put this in a frame at your pond, with a gutter to the field, and the water walks there by itself.
  Ben: What do you want for it?
  Tobias: To hear it run up here for once. Go to bed. I work better when nobody holds the lamp.
  clear brass_wheel
  set pump_promised

node tobias_chat
  [!tobias_chat1] goto tobias_chat1
  [!tobias_chat2] goto tobias_chat2
  Tobias: Everything. Measure twice, then do it anyway.

node tobias_chat1
  set tobias_chat1
  Tobias: The street. It's two hands longer than last year. I've told the mayor. He asked me to measure it again, but shorter.

node tobias_chat2
  set tobias_chat2
  Tobias: The doors. Every house here has one more than it needs. Nobody remembers asking me for them.

node tobias_present
  [today_present_tobias] Tobias: You've already given me one. I've got two ears, and there's a pencil in each.
  [!today_present_tobias] event present_tobias

node present_tobias
  Tobias: Thank you. Solid work. Who built it? Ah. It grew.

node present_loved_tobias
  Tobias: A pepper! I eat them like apples. It keeps the sawdust down.

node tobias_one
  set tobias_one
  Tobias: You'll have heard it at the inn. My brother Emil went down the well. Not with Odette. Eleven years before her.
  Tobias: He only wanted to fetch his hat. I held the rope. Then I held a rope with nothing on it.
  Ben: I'm sorry.
  Tobias: It was a really ugly hat.
  goto tobias

node tobias_two
  set tobias_two
  Tobias: Give me that watering can of yours. Twelve plants and it's empty? That's not a can, that's a cup.
  : He takes it apart, says "hm", and puts it together again around a bigger middle.
  : From now on the watering can is good for 20 plants.
  goto tobias

# --- Dr. Aas, the apothecary. She is ill from the Under herself, and does not say so. ---------------

node aas
  [!met_aas] goto aas_first
  [!today_aas] friend aas 1
  set today_aas
  [level_aas>=1, !aas_one] goto aas_one
  [level_aas>=2, !aas_two] goto aas_two
  [first_descent, !samples_asked] goto aas_samples_ask
  Dr. Aas: Tongue out. Thank you. You can put it back in.
  > [samples_asked, !samples_done, compost>=3] Three bags of compost. -> aas_samples
  > [skill>=1] Can you make me forget a trick? -> aas_unlearn
  > Are you looking for something? -> aas_chat
  > I brought you something. -> aas_present
  > Good day, Doctor. -> end

node aas_first
  Dr. Aas: Stop. Don't breathe. Good. Breathe. You're healthy. That's rare here, do you want to keep it?
  Ben: I'd like to, yes.
  Dr. Aas: Sunniva Aas, apothecary. The shop is closed until I've found out why my plants grow at night.
  : She coughs into a handkerchief, looks at it, and puts it away quickly.
  Dr. Aas: Dust.
  set met_aas
  set today_aas
  friend aas 1

node aas_samples_ask
  Dr. Aas: You have soil on your boots that isn't from here. Stand still. No. Stand still more quietly.
  Dr. Aas: Bring me three bags of that compost from down there. 45 coins, and I won't ask how you got it.
  set samples_asked
  > [compost>=3] Three bags, here. -> aas_samples
  > I'll bring some. -> end

node aas_samples
  take compost 3
  give money 45
  friend aas 6
  set samples_done
  : She puts a pinch of it under a glass. Something under the glass moves over to make room for her eye.
  Dr. Aas: Marvellous. It isn't soil at all. It's things that somebody gave up on. And they are still working.

# M4: she takes a skill back, so the point can go elsewhere.
node aas_unlearn
  Dr. Aas: Hands remember what heads forget. The other way round costs a little. Fifteen coins, and a tea that tastes of nothing.
  Dr. Aas: Afterwards your hands are as new. You choose again, in your bag, whenever you like.
  > [money>=15] Pour the tea. -> aas_unlearn_done
  > I'll keep it. -> end

node aas_unlearn_done
  take money 15
  clear skills
  : The tea tastes of nothing, as promised. Ben's hands feel oddly polite.
  Dr. Aas: There. Try not to learn the same thing twice. Or do, it's your money.

node aas_chat
  [!aas_chat1] goto aas_chat1
  [!aas_chat2] goto aas_chat2
  Dr. Aas: Always. I usually find something else.

node aas_chat1
  set aas_chat1
  Dr. Aas: A snail with two houses. It moves in on Mondays. I'd like to know where it spends the rest of the week.

node aas_chat2
  set aas_chat2
  Dr. Aas: My glasses. They're on my nose, I know that. I'm looking for the ones with which I could see why.

node aas_present
  [today_present_aas] Dr. Aas: One sample a day. Otherwise I mix up the labels.
  [!today_present_aas] event present_aas

node present_aas
  Dr. Aas: Interesting. I'll boil half and talk to the other half.

node present_loved_aas
  Dr. Aas: Ore! It's warm. Did you notice that it's warm? Nobody ever notices that it's warm.

node aas_one
  set aas_one
  Dr. Aas: You've seen me cough, and you haven't asked. Thank you. Most people ask, and then they're the ones who need a chair.
  Ben: Should I ask?
  Dr. Aas: When I know the answer. I went down there only once, for a flower. It was a very good flower.
  goto aas

node aas_two
  set aas_two
  Dr. Aas: Take this ointment. If they carry you home again, you'll wake up with your pockets a little fuller than before.
  Ben: How does an ointment do that?
  Dr. Aas: You hold on to things better.
  : From now on Ben keeps three quarters of what he found when he goes down in the cellar.
  goto aas

# --- Mayor Quill. He signed the arrangement and knows the price. ------------------------------------

node quill
  [!met_quill] goto quill_first
  [!today_quill] friend quill 1
  set today_quill
  [level_quill>=1, !quill_one] goto quill_one
  [level_quill>=2, !quill_two] goto quill_two
  [day>=2, !form_done] goto quill_form
  Quill: Ah, the farm! All calm? Say yes.
  > What does a mayor do all day? -> quill_chat
  > I brought you something. -> quill_present
  > All calm, Mr. Mayor. -> end

node quill_first
  Quill: Good day, good day! Anselm Quill, the mayor. Everything is calm here. Has anybody told you anything else?
  Ben: I've only been here since last night.
  Quill: Excellent. Keep it up.
  Quill: The farm is in good hands, the well is dry, the nights are quiet. That's how it says so in the book, and I wrote the book.
  set met_quill
  set today_quill
  friend quill 1

node quill_form
  Quill: There's one small matter. Form 7b: "Reason for moving here". One line is enough. It's for the cabinet.
  > I'll sign the empty line. -> quill_form_empty
  > I sign here: "Inherited a well." -> quill_form_well

node quill_form_empty
  : Ben signs under nothing at all. Quill blows on the ink, deeply satisfied.
  Quill: "No reason." Wonderful! Do you know how much work reasons make?
  set form_done
  friend quill 6

node quill_form_well
  : Quill's pen stops above the word "well".
  Quill: Let's write "garden". It's calmer.
  set form_done
  friend quill 6

node quill_chat
  [!quill_chat1] goto quill_chat1
  [well_done, !quill_chat2] goto quill_chat2
  Quill: I walk up and down, so that people can see there's nothing to see.

node quill_chat1
  set quill_chat1
  Quill: I count the street lamps. Six. There have always been six. On some nights it's seven, then I go to bed early.

node quill_chat2
  set quill_chat2
  Quill: You have repaired the well. I see. No, no, I'm sitting down because I like this stone.

node quill_present
  [today_present_quill] Quill: Two gifts in one day would be a bribe. One is a custom.
  [!today_present_quill] event present_quill

node present_quill
  Quill: For the town! That's me. Thank you.

node present_loved_quill
  Quill: A cabbage. The calmest of all vegetables.

node quill_one
  set quill_one
  Quill: Odette sat at my table every Sunday. She always took the chair by the door. I thought that was politeness.
  Quill: I asked her for one extra night once. One. I have written down every night since then.
  goto quill

node quill_two
  set quill_two
  Quill: The council has decided that the farm gets 10 coins every morning. For the preservation of calm. The council is me.
  : From now on there are 10 coins on the doorstep every morning.
  goto quill

# --- Wick, a child who wants to see a monster and has already befriended one -----------------------

node wick
  [!met_wick] goto wick_first
  [!today_wick] friend wick 1
  set today_wick
  [supper_list, !list_wick] goto wick_list
  [level_wick>=1, !wick_one] goto wick_one
  [level_wick>=2, !wick_two] goto wick_two
  [met_lunch, !picnic_asked] goto wick_picnic_ask
  Wick: Did you see a monster today? I did. It was small. It had your hair.
  > [picnic_asked, !picnic_done, carrot>=2] Two carrots for the picnic. -> wick_picnic
  > What are you playing? -> wick_chat
  > I brought you something. -> wick_present
  > See you, Wick. -> end

node wick_first
  Wick: You're the one who's running away.
  Ben: ...Who says that?
  Wick: Nobody. You looked behind you three times. I'm Wick. I'm running away too, but only until supper.
  set met_wick
  set today_wick
  friend wick 1

node wick_picnic_ask
  Wick: You've met him! The saucepan! He's nice, isn't he? He doesn't bite. He only borrows.
  Ben: You know Lunch?
  Wick: He's called LUNCH? That's so much better than mine. I called him Gregor. Two carrots and we'll have a picnic, all three of us.
  set picnic_asked
  > [carrot>=2] Two carrots, here. -> wick_picnic
  > Tomorrow. -> end

node wick_picnic
  take carrot 2
  friend wick 6
  set picnic_done
  : They sit on the fence. Wick bites into one carrot. The other one disappears under a lid.
  Wick: He always takes half of it to the well. I think he's feeding somebody.
  Wick: I do that too, sometimes. But I'm not allowed to say so.

# M5c: the small, muddy hand on the supper list is Wick's.
node wick_list
  set list_wick
  friend wick 4
  : Ben unfolds the supper list. Wick sees the last page and goes very still, which for Wick takes a lot of effort.
  Ben: Is this yours?
  Wick: ...No.
  Wick: Yes.
  Wick: It was lying behind the inn, in the rain. All the names had stopped. Somebody had to write one.
  Wick: I can't carry soup down a well. But Lunch can carry what I give him. He knows a shortcut through the keyhole.
  Wick: He has to take his pan off for it. He hates that.
  Ben: So that's why he steals.
  Wick: He doesn't steal! He borrows. For somebody.
  > Your secret is safe with me. -> wick_list_safe
  > Put my name on it too. -> wick_list_turn

node wick_list_safe
  Wick: It wasn't a secret. Nobody asked.

node wick_list_turn
  : Ben writes "Ben" under the last line. Wick writes "Wick" under that again, so it isn't alone.
  Wick: A list with one name on it is just a name.

node wick_chat
  [!wick_chat1] goto wick_chat1
  [!wick_chat2] goto wick_chat2
  Wick: Being invisible. It works best when nobody looks.

node wick_chat1
  set wick_chat1
  Wick: Knock on every door and run away. But one door knocked back. I'm not telling you which one.

node wick_chat2
  set wick_chat2
  [!cat_home] Wick: Follow the cat. It goes round the pond, then past the shop, then round the pond. I think it's on duty.
  [cat_home] Wick: The cat's stopped doing its round. Have you got it? You've got it.

node wick_present
  [today_present_wick] Wick: You've already given me one! Do grown-ups not count?
  [!today_present_wick] event present_wick

node present_wick
  Wick: I'm going to keep this FOREVER. Or swap it.

node present_loved_wick
  Wick: A carrot! I know somebody who eats those with the peel and the plate.

node wick_one
  set wick_one
  Wick: If I tell you a secret, you have to tell me one too.
  Ben: I can't swim.
  Wick: That's a good one. Mine is: there's a hole behind the third barrel at the inn, and it's warm in there. It breathes.
  goto wick

node wick_two
  set wick_two
  Wick: Lunch and I have a job now. We collect the crumbly stuff that comes up at night, and put a bag on your doorstep.
  : From now on there is a bag of compost on the doorstep every morning.
  goto wick

# --- The cat, and the house ----------------------------------------------------------------------------

node cat
  [today_cat] : The cat has been stroked today. It has ticked you off its list.
  [today_cat] end
  set today_cat
  [cat_home] goto cat_farm
  [cat_strokes_2] goto cat_follows
  [cat_strokes_1] goto cat_second
  set cat_strokes_1
  [!met_cat] : A ginger cat. It looks at Ben as if he were late.
  set met_cat
  : It allows three strokes. At the fourth it remembers an appointment.

# On the third day it has made up its mind.
node cat_second
  set cat_strokes_2
  : The cat leans against his boot before he has even bent down.
  : It allows five strokes. It seems to be counting something else.

node cat_follows
  set cat_home
  : Ben straightens up to go. The cat stands up too.
  Ben: No. You have a town.
  : The cat looks at the town, and then at him, and sets off towards the farm.
  event cat_follows

node cat_farm
  [missed>=1] goto cat_missed
  [!cat_doorstep] goto cat_doorstep
  [!cat_boot] goto cat_boot
  clear cat_doorstep
  clear cat_boot
  : The cat purrs with its eyes shut. The farm is, so far, acceptable.

node cat_missed
  : The cat taps the ripe one with a paw, and looks at Ben. Then it taps it again.
  Ben: I saw it. I was busy.

node cat_doorstep
  set cat_doorstep
  : The cat has taken the warm step by the door, all of it.

node cat_boot
  set cat_boot
  : The cat inspects his boot for news of the cellar, and finds some it does not like.

node house_stove
  [oil_known] goto house_stove_oil
  [!soup_done] : A stove. Somebody left it very clean, the way you do when you mean to come back.
  [soup_done] : Ben tries to cook Iwan's soup again. He browns the onions last. It shows.

# M5a: one pepper fills the flask again: three charges, each oils the blade until it sets a root alight.
node house_stove_oil
  [oil>=3] : The flask of pepper oil is full. Enough for three blades.
  [oil>=3] end
  [pepper<1] : For pepper oil Ben needs a pepper. Iwan was very firm about the seeds.
  [pepper<1] end
  : Odette's old flask stands by the stove. One pepper, chopped fine, seeds and all, and a pan of oil.
  > Cook pepper oil (1 pepper). -> stove_oil
  > Not now. -> end

node stove_oil
  take pepper 1
  set oil_cooked
  sound sizzle
  [oil>=2] goto stove_oil_one
  [oil>=1] goto stove_oil_two
  give oil 3
  goto stove_oil_done

node stove_oil_one
  give oil 1
  goto stove_oil_done

node stove_oil_two
  give oil 2
  goto stove_oil_done

node stove_oil_done
  : The kitchen smells like an argument. Ben strains the oil into the flask. Enough for three blades.
  : In the cellar the flask comes along with the food. The next root an oiled blade meets catches fire.

node house_table
  : The letter lies on the table. "If you ever have to leave quickly, the farm is yours. Do not repair the well first."
  [well_done] : Beside it lies the note. The handwriting is the same. The ink is still wet, two days later.
  [!well_done] : On the back somebody has drawn a bowl of soup.

node house_books
  [!read_books] goto house_books_first
  : "Roots and How to Reason with Them." Half of the pages are pressed flowers. One of them has teeth.

node house_books_first
  set read_books
  : Odette's books: "Knots for Two", "Roots and How to Reason with Them", and a cookbook with only one recipe.
  : The recipe is for onions. It says "brown them first" and is underlined four times.
